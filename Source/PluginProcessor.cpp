#include "PluginProcessor.h"
#include "Presets.h"

RockMachineProcessor::RockMachineProcessor()
    : juce::AudioProcessor (BusesProperties()
          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NocturneVX3", createParameterLayout())
{
    for (int i = 0; i < P::NumParams; ++i)
        params[(size_t) i] = apvts.getRawParameterValue (P::idStr (i));
    loadFactoryPreset (0);
}

bool RockMachineProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet(), in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void RockMachineProcessor::setParam (int id, float plain)
{
    auto* p = apvts.getParameter (P::idStr (id));
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (plain));
    p->endChangeGesture();
}

void RockMachineProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    opto.prepare (sr);
    eq.prepare (sr);
    coreType = (int) param (P::type);
    coreMode = (int) param (P::mode);
    machine.prepare (sr, coreType, n85::HiFi);          // allocate every buffer once for the largest rate
    machine.prepare (sr, coreType, n85::Original);
    machine.prepare (sr, coreType, coreModeFor (coreMode));
    tape.prepare (sr);
    tapeStep = (float) (1.0 / (0.02 * sr));
    tapeAmt = coreMode == 2 ? 1.0f : 0.0f;
    lastTone = -1.0f;
    for (auto* a : { &toneLP, &toneHi, &toneLo }) for (auto& b : *a) b.reset();
    fadeStep = (float) (1.0 / (0.012 * sr));
    onStep = (float) (1.0 / (0.02 * sr));
    fade = 1.0f;
    on = param (P::power) > 0.5f ? 1.0f : 0.0f;
    duckAtt = 1.0 - std::exp (-1.0 / (0.008 * sr));
    duckRel = 1.0 - std::exp (-1.0 / (0.30 * sr));
    duckEnv = 0.0;
    for (auto* s : { &outG, &dryG, &wetG, &widthS, &duckS }) s->reset (sr, 0.03);
    work.setSize (2, juce::jmax (1, samplesPerBlock), false, false, true);
    setLatencySamples (0);
}

void RockMachineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int nIn = getTotalNumInputChannels(), nOut = getTotalNumOutputChannels(), N = buffer.getNumSamples();
    for (int c = nIn; c < nOut; ++c) buffer.clear (c, 0, N);
    if (work.getNumSamples() < N) work.setSize (2, N, false, false, true);

    // ---- colour stages: COMP -> EQ (on a copy, so POWER can bypass cleanly) ----
    work.copyFrom (0, 0, buffer, 0, 0, N);
    work.copyFrom (1, 0, buffer, nIn > 1 ? 1 : 0, 0, N);
    float* wl = work.getWritePointer (0);
    float* wr = work.getWritePointer (1);
    vx::Opto::Settings os;
    os.peak = param (P::peak); os.gainDb = param (P::compGain); os.tube = param (P::tube);
    os.emphasis = param (P::emphasis); os.mix = param (P::compMix); os.limit = param (P::limit) > 0.5f;
    opto.set (os);
    opto.process (wl, wr, N);
    grMeter = (float) opto.grDb();
    float gains[7];
    for (int b = 0; b < 7; ++b) gains[b] = param (P::eq60 + b);
    eq.set (gains, param (P::color));
    eq.process (wl, wr, N);

    // ---- SPACE ----
    const int wantType = (int) param (P::type), wantMode = (int) param (P::mode);
    n85::Core::Settings s;
    s.type = wantType; s.mode = coreModeFor (coreMode);
    s.time = param (P::time); s.predelay = param (P::predelay); s.size = sizeFromTime (s.time);
    s.diffusion = 0.7f; s.high = 0.1f + 0.9f * param (P::tone); s.lowcut = param (P::lowcut);
    s.dirt = 0.0f; s.chaos = 0.0f; s.freeze = false;
    machine.getCore().set (s);
    machine.dirt = 0.0f;
    // TONE colours the reverb itself: 0 = dark, muffled tail ; 5 = natural ; 10 = bright, airy, sparkly
    const float tn = param (P::tone);
    if (std::abs (tn - lastTone) > 0.002f)
    {
        lastTone = tn;
        // 4..6 = the machine's own HF damping only (as on the original rack: HIGH 0.4..0.6) ; below: filtered darker ;
        // above: presence boost on the tail
        const double fc = std::min (20000.0, 1100.0 * std::pow (18.0, (double) tn / 0.4));
        for (int c = 0; c < 2; ++c)
        {
            toneLP[(size_t) c].set (vx::Bq::LP, sr, fc, 0.6, 0.0);
            toneHi[(size_t) c].set (vx::Bq::HighShelf, sr, 4000.0, 0.7, 7.0 * std::max (0.0, (tn - 0.6) / 0.4));
            toneLo[(size_t) c].set (vx::Bq::LowShelf, sr, 300.0, 0.7, 5.0 * std::max (0.0, (0.4 - tn) / 0.4));
        }
    }
    const bool change = wantType != coreType || wantMode != coreMode;

    const float mix = param (P::revMix);
    dryG.setTargetValue (std::min (1.0f, 2.0f * (1.0f - mix)));
    wetG.setTargetValue (std::min (1.0f, 2.0f * mix));
    outG.setTargetValue (juce::Decibels::decibelsToGain (param (P::outGain)));
    widthS.setTargetValue (param (P::width));
    duckS.setTargetValue (param (P::duck));
    const bool powerOn = param (P::power) > 0.5f;

    const float* inL = buffer.getReadPointer (0);
    const float* inR = buffer.getReadPointer (nIn > 1 ? 1 : 0);
    float* oL = buffer.getWritePointer (0);
    float* oR = buffer.getWritePointer (nOut > 1 ? 1 : 0);
    for (int i = 0; i < N; ++i)
    {
        const float xl = wl[i], xr = wr[i];
        const float mono = 0.5f * (xl + xr);
        if (change)
        {
            fade -= fadeStep;
            if (fade <= 0.0f)
            {
                fade = 0.0f;
                if (wantMode != coreMode)
                {
                    const bool engineChange = coreModeFor (wantMode) != coreModeFor (coreMode);
                    coreMode = wantMode; coreType = wantType; s.mode = coreModeFor (coreMode);
                    if (engineChange) { machine.prepare (sr, coreType, s.mode); machine.getCore().set (s); }
                    else machine.getCore().setType (coreType);
                }
                else if (wantType != coreType) { coreType = wantType; machine.getCore().setType (coreType); }
            }
        }
        else if (fade < 1.0f) fade = std::min (1.0f, fade + fadeStep);

        float rl = 0.0f, rr = 0.0f;
        machine.process (mono, rl, rr);
        rl = (float) toneLo[0] (toneHi[0] (toneLP[0] (rl)));
        rr = (float) toneLo[1] (toneHi[1] (toneLP[1] (rr)));
        // WIDTH on the reverb: 0 = mono, 50 % = as designed, 100 % = extra wide
        const float wd = widthS.getNextValue();
        const float mid = 0.5f * (rl + rr), side = 0.5f * (rl - rr) * (wd * 2.0f);
        rl = mid + side; rr = mid - side;
        // DUCK: the reverb steps back while you play and blooms in the gaps
        const double a = std::abs ((double) mono);
        duckEnv += (a - duckEnv) * (a > duckEnv ? duckAtt : duckRel);
        const float dk = duckS.getNextValue();
        const float duckGain = 1.0f - dk * 0.9f * (float) std::min (1.0, duckEnv * 10.0);
        const float k = fade * wetG.getNextValue() * duckGain;
        const float dg = dryG.getNextValue();
        const float og = outG.getNextValue();
        float yl = xl * dg + rl * k, yr = xr * dg + rr * k;
        // TAPE mode: the whole sound through the tape deck
        tapeAmt = wantMode == 2 ? std::min (1.0f, tapeAmt + tapeStep) : std::max (0.0f, tapeAmt - tapeStep);
        tape.process (yl, yr, tapeAmt);
        yl *= og; yr *= og;
        // POWER: off = the untouched input
        on = powerOn ? std::min (1.0f, on + onStep) : std::max (0.0f, on - onStep);
        yl = inL[i] + (yl - inL[i]) * on;
        yr = inR[i] + (yr - inR[i]) * on;
        if (! std::isfinite (yl)) yl = 0.0f;
        if (! std::isfinite (yr)) yr = 0.0f;
        oL[i] = juce::jlimit (-2.0f, 2.0f, yl);
        if (nOut > 1) oR[i] = juce::jlimit (-2.0f, 2.0f, yr);
        else oL[i] = juce::jlimit (-2.0f, 2.0f, 0.5f * (yl + yr));
    }
}

// ---- presets -----------------------------------------------------------------------
static std::vector<int> presetParams()
{
    std::vector<int> v;
    for (int i = 0; i < P::NumParams; ++i) if (i != P::power && i != P::outGain) v.push_back (i);
    return v;
}

int RockMachineProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }
const juce::String RockMachineProcessor::getProgramName (int i)
{
    const auto& p = getFactoryPresets();
    return juce::isPositiveAndBelow (i, (int) p.size()) ? juce::String (p[(size_t) i].name) : juce::String();
}
void RockMachineProcessor::setCurrentProgram (int i) { loadFactoryPreset (i); }

void RockMachineProcessor::loadFactoryPreset (int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentPreset = index;
    const auto& p = presets[(size_t) index];
    setParam (P::peak, p.peak); setParam (P::compGain, p.cgain); setParam (P::tube, p.tube); setParam (P::emphasis, p.emph);
    setParam (P::compMix, p.cmix); setParam (P::limit, (float) p.limit);
    for (int b = 0; b < 7; ++b) setParam (P::eq60 + b, p.eq[b]);
    setParam (P::color, p.color);
    setParam (P::type, (float) p.type); setParam (P::time, p.time); setParam (P::predelay, p.pre); setParam (P::tone, p.tone);
    setParam (P::revMix, p.rmix); setParam (P::lowcut, p.lowcut); setParam (P::width, p.width); setParam (P::duck, p.duck);
    setParam (P::mode, (float) p.mode);
    apvts.state.setProperty ("presetName", p.name, nullptr);
    apvts.state.setProperty ("presetFile", "", nullptr);
}

int RockMachineProcessor::programNumber() const
{
    const auto f = currentUserPreset();
    if (f.existsAsFile()) { const int k = userPresets().indexOf (f); if (k >= 0) return (int) getFactoryPresets().size() + k + 1; }
    return currentPreset + 1;
}

void RockMachineProcessor::stepProgram (int d)
{
    const int nf = (int) getFactoryPresets().size();
    auto user = userPresets();
    const int n = nf + user.size();
    int cur = programNumber() - 1;
    cur = ((cur + d) % n + n) % n;
    if (cur < nf) loadFactoryPreset (cur);
    else loadPresetFromFile (user[cur - nf]);
}

juce::Array<juce::File> RockMachineProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.vx3preset");
    files.sort();
    return files;
}

juce::File RockMachineProcessor::userPresetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Nocturne VX-3 Presets");
    d.createDirectory();
    return d;
}

bool RockMachineProcessor::savePreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim().toUpperCase()).substring (0, 24);
    if (name.isEmpty()) return false;
    const auto f = userPresetFolder().getChildFile (name + ".vx3preset");
    juce::XmlElement xml ("NocturneVX3Preset");
    for (int id : presetParams()) xml.setAttribute (P::idStr (id), (double) param (id));
    if (! xml.writeTo (f)) return false;
    apvts.state.setProperty ("presetName", name, nullptr);
    apvts.state.setProperty ("presetFile", f.getFullPathName(), nullptr);
    return true;
}

bool RockMachineProcessor::loadPresetFromFile (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("NocturneVX3Preset")) return false;
    for (int id : presetParams())
        if (xml->hasAttribute (P::idStr (id))) setParam (id, (float) xml->getDoubleAttribute (P::idStr (id)));
    apvts.state.setProperty ("presetName", f.getFileNameWithoutExtension().toUpperCase(), nullptr);
    apvts.state.setProperty ("presetFile", f.getFullPathName(), nullptr);
    return true;
}

void RockMachineProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    apvts.state.setProperty ("factoryIndex", currentPreset, nullptr);
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void RockMachineProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPreset = (int) apvts.state.getProperty ("factoryIndex", 0);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RockMachineProcessor(); }

#include "PluginEditor.h"
#include "Presets.h"

juce::AudioProcessorEditor* RockMachineProcessor::createEditor() { return new RockMachineEditor (*this); }

using namespace vxui;

namespace { const juce::Colour cyan (0xff7fe8f5), frameCol (0xff5c6066); }

RockMachineEditor::RockMachineEditor (RockMachineProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p)
{
    bg = skin::image ("vx_bg.jpg");
    menuLaf.setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    menuLaf.setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d0f10));
    menuLaf.setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff1f6f7c));
    menuLaf.setColour (juce::PopupMenu::textColourId, ink);
    menuLaf.setColour (juce::PopupMenu::headerTextColourId, cyan);
    tips.setLookAndFeel (&menuLaf);

    content.setSize ((int) lay::W, (int) lay::totalH);
    addAndMakeVisible (content);

    struct K { float x, y, r; int id; const char* title; float baked; const char* tip; };
    const K ks[] = {
        { lay::compX[0], lay::row1, 13.0f, P::peak,     "PEAK REDUCTION", bakedAngle::peak, "PEAK REDUCTION: how much the optical compressor works (watch the needle)" },
        { lay::compX[1], lay::row1, lay::kr, P::compGain, "GAIN",           bakedAngle::gain, "GAIN: level after the compressor" },
        { lay::compX[2], lay::row1, lay::kr, P::tube,     "TUBE",           bakedAngle::tube, "TUBE: tube make-up stage - from clean to warm, thick and slightly driven" },
        { lay::compX[0], lay::row2, lay::kr, P::emphasis, "EMPHASIS",       bakedAngle::emph, "EMPHASIS: left = thicker, chestier low-mids (and the compressor reacts to the bass); right = smoother, rounder top (it reacts to the highs)" },
        { lay::compX[1], lay::row2, lay::kr, P::compMix,  "MIX",            bakedAngle::cmix, "MIX: parallel compression - blend of the compressed and the direct sound" },
        { lay::colorX, lay::colorY, lay::colorR, P::color, "COLOR",         bakedAngle::color, "COLOR: left = clean, tight EQ; right = broad passive curves + transformer: more low-end weight, rounder top, a little saturation" },
        { lay::spX[0], lay::row1, 14.0f,   P::type,     "TYPE",             bakedAngle::type, "TYPE: HALL / ROOM / VOCAL / PLATE / EARLY / GATE / REVERSE" },
        { lay::spX[1], lay::row1, lay::kr, P::time,     "TIME",             bakedAngle::time, "TIME: reverb time (GATE / REVERSE / EARLY: liveness)." },
        { lay::spX[2], lay::row1, lay::kr, P::predelay, "PRE-DELAY",        bakedAngle::pre, "PRE-DELAY: VINTAGE / TAPE up to 50 ms, CLEAN up to 500 ms" },
        { lay::spX[3], lay::row1, lay::kr, P::tone,     "TONE",             bakedAngle::tone, "TONE: colour of the reverb - left = dark, muffled tail; middle = natural; right = bright, airy, sparkly" },
        { lay::spX[0], lay::row2, lay::kr, P::revMix,   "MIX",              bakedAngle::rmix, "MIX: dry / reverb balance (50 % = both at full level)" },
        { lay::spX[1], lay::row2, lay::kr, P::lowcut,   "LOW CUT",          bakedAngle::lowcut, "LOW CUT: removes the lows from the reverb only (no mud)" },
        { lay::spX[2], lay::row2, lay::kr, P::width,    "WIDTH",            bakedAngle::width, "WIDTH: stereo width of the reverb (0 = mono, 50 % = normal, 100 % = extra wide)" },
        { lay::spX[3], lay::row2, lay::kr, P::duck,     "DUCK",             bakedAngle::duck, "DUCK: the reverb steps back while you play and blooms in the gaps" },
        { lay::outX, lay::outY, lay::outR, P::outGain,  "OUTPUT",           bakedAngle::out, "OUTPUT: output level" },
    };
    for (const auto& k : ks)
    {
        auto kn = std::make_unique<PhotoKnob> (bg, k.x, k.y, k.r, k.baked, k.title, popup, k.id != P::outGain);
        kn->setTooltip (k.tip);
        content.addAndMakeVisible (*kn);
        atts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, P::idStr (k.id), *kn));
        auto* prm = proc.apvts.getParameter (P::idStr (k.id));
        kn->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        knobs.push_back (std::move (kn));
    }
    const char* fl[7] = { "60 Hz", "150 Hz", "400 Hz", "1 kHz", "2.5 kHz", "6 kHz", "12 kHz" };
    for (int b = 0; b < 7; ++b)
    {
        auto f = std::make_unique<Fader> (lay::faderX0 + lay::faderDX * (float) b, fl[b], popup);
        f->setTooltip (juce::String ("EQ ") + fl[b] + " (double-click = 0 dB)");
        content.addAndMakeVisible (*f);
        atts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, P::idStr (P::eq60 + b), *f));
        f->setDoubleClickReturnValue (true, 0.0);
        faders.push_back (std::move (f));
    }
    limit = std::make_unique<Toggle> (lay::compX[2], lay::row2, "COMP", "LIMIT", false);
    limit->get = [this] { return proc.param (P::limit) > 0.5f; };
    limit->set = [this] (bool v) { proc.setParam (P::limit, v ? 1.0f : 0.0f); };
    limit->setTooltip ("COMP / LIMIT: gentle 3:1 or hard limiting");
    content.addAndMakeVisible (*limit);
    modeSw.get = [this] { return (int) proc.param (P::mode); };
    modeSw.set = [this] (int m) { proc.setParam (P::mode, (float) m); };
    modeSw.setTooltip ("VINTAGE: the 16-bit / 31.25 kHz / 12 kHz machine sound. CLEAN: same reverbs, full bandwidth. TAPE: vintage reverb + the whole sound through a worn tape deck (soft saturation, head bump, rounded top, slight wow)");
    content.addAndMakeVisible (modeSw);
    power.onClick = [this] { proc.setParam (P::power, proc.param (P::power) > 0.5f ? 0.0f : 1.0f); };
    power.setTooltip ("POWER (off = untouched signal)");
    content.addAndMakeVisible (power);
    vfd.onClick = [this] { showProgramMenu(); };
    vfd.setTooltip ("Click: program list");
    content.addAndMakeVisible (vfd);
    content.addAndMakeVisible (vu);
    progKey = std::make_unique<Key> (juce::Rectangle<float> ({ lay::progX0, lay::progY0 }, juce::Point<float> { lay::progX1, lay::progY1 }));
    progKey->onClick = [this] { showProgramMenu(); };
    progKey->setTooltip ("PROGRAM: program list (factory and yours)");
    saveKey = std::make_unique<Key> (juce::Rectangle<float> ({ lay::saveX0, lay::saveY0 }, juce::Point<float> { lay::saveX1, lay::saveY1 }));
    saveKey->onClick = [this] { askPresetName(); };
    saveKey->setTooltip ("SAVE: save your settings as a new preset");
    content.addAndMakeVisible (*progKey);
    content.addAndMakeVisible (*saveKey);
    content.addChildComponent (popup);

    for (int i = 0; i < P::NumParams; ++i) last[(size_t) i] = proc.param (i);

    setResizable (true, true);
    const double ratio = lay::W / lay::totalH;
    getConstrainer()->setFixedAspectRatio (ratio);
    setResizeLimits ((int) (lay::W * 1.0f), (int) (lay::totalH * 1.0f), (int) (lay::W * 2.8f), (int) (lay::totalH * 2.8f));
    const int screenW = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr
                        ? juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea.getWidth() : 1600;
    const int w = juce::jlimit ((int) (lay::W * 1.3f), (int) (lay::W * 2.0f), (int) (screenW * 0.72));
    setSize (w, (int) std::round (w / ratio));
    timerCallback();
    startTimerHz (30);
}

RockMachineEditor::~RockMachineEditor() { tips.setLookAndFeel (nullptr); stopTimer(); }

void RockMachineEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black); }
void RockMachineEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / lay::W)); }

void RockMachineEditor::Content::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (ed.bg, juce::Rectangle<float> (0.0f, 0.0f, lay::W, lay::H));
}

void RockMachineEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const bool on = proc.param (P::power) > 0.5f;
    int changed = 0, which = -1;
    for (int i = 0; i < P::NumParams; ++i)
        if (proc.param (i) != last[(size_t) i]) { ++changed; which = i; last[(size_t) i] = proc.param (i); }
    if (changed == 1 && which != P::power) { touched = which; touchedUntil = now + 1600.0; }
    else if (changed > 2) touched = -1;

    const auto nm = proc.getPresetName();
    if (nm != shownPreset)
    {
        shownPreset = nm; progNum = proc.programNumber(); touched = -1;     // the disk is read only when the program changes
        // a factory program: say what it does to the sound for a few seconds
        const auto& fp = getFactoryPresets();
        descText = {};
        if (! proc.currentUserPreset().existsAsFile() && juce::isPositiveAndBelow (proc.getCurrentProgram(), (int) fp.size())
             && nm == fp[(size_t) proc.getCurrentProgram()].name)
            descText = fp[(size_t) proc.getCurrentProgram()].desc;
        descUntil = now + 4500.0;
    }

    juce::String l1 = juce::String (juce::jlimit (0, 99, progNum)).paddedLeft ('0', 2) + " " + shownPreset;
    juce::String l2;
    if (touched < 0 && descText.isNotEmpty() && now < descUntil) l2 = descText;
    else if (touched >= 0 && now < touchedUntil)
    {
        auto* prm = proc.apvts.getParameter (P::idStr (touched));
        l2 = prm->getName (40).toUpperCase() + "  " + prm->getText (prm->getValue(), 40);
        if (touched == P::predelay)
            l2 = "PRE-DELAY  " + juce::String (juce::roundToInt (n85::Core::predelayMs (RockMachineProcessor::coreModeFor ((int) proc.param (P::mode)), proc.param (P::predelay)))) + " ms";
    }
    else
    {
        touched = -1;
        const float t = proc.param (P::time);
        const juce::String tt = n85::Core::infinite (RockMachineProcessor::coreModeFor ((int) proc.param (P::mode)), t) ? juce::String ("INF") : (t < 10.0f ? juce::String (t, 1) + "s" : juce::String (juce::roundToInt (t)) + "s");
        l2 = Choices::types[(int) proc.param (P::type)] + "  -  " + Choices::modes[(int) proc.param (P::mode)] + "  -  " + tt;
    }
    vfd.set (l1, l2, on);
    vu.set (on ? proc.grMeter.load() : 0.0f, on);
    power.set (on);
    limit->refresh();
    modeSw.refresh();
}

void RockMachineEditor::showProgramMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (&menuLaf);
    const auto& presets = getFactoryPresets();
    const bool userActive = proc.currentUserPreset().existsAsFile();
    juce::String cat;
    juce::PopupMenu sub;
    auto flush = [&] { if (cat.isNotEmpty()) m.addSubMenu (cat, sub); sub = juce::PopupMenu(); sub.setLookAndFeel (&menuLaf); };
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        if (cat != presets[(size_t) i].cat) { flush(); cat = presets[(size_t) i].cat; }
        sub.addItem (i + 1, juce::String (i + 1).paddedLeft ('0', 2) + "  " + juce::String (presets[(size_t) i].name).paddedRight (' ', 21)
                            + "   " + juce::String (presets[(size_t) i].desc).toLowerCase(), true, ! userActive && i == proc.getCurrentProgram());
    }
    flush();
    auto user = proc.userPresets();
    m.addSeparator();
    m.addSectionHeader ("MY PRESETS");
    if (user.isEmpty()) m.addItem (-1, "(none yet - press SAVE)", false);
    for (int i = 0; i < user.size(); ++i)
        m.addItem (500 + i, juce::String ((int) presets.size() + i + 1).paddedLeft ('0', 2) + "  " + user[i].getFileNameWithoutExtension(), true, user[i] == proc.currentUserPreset());
    m.addSeparator();
    m.addItem (1000, "Save as new preset...");
    m.addItem (1001, "Previous program");
    m.addItem (1002, "Next program");
    m.addItem (1003, "Open presets folder");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&vfd).withMinimumWidth (260), [this, user] (int r)
    {
        if (r <= 0) return;
        if (r < 500) proc.setCurrentProgram (r - 1);
        else if (r < 1000) { if (r - 500 < user.size()) proc.loadPresetFromFile (user[r - 500]); }
        else if (r == 1000) askPresetName();
        else if (r == 1001) proc.stepProgram (-1);
        else if (r == 1002) proc.stepProgram (1);
        else RockMachineProcessor::userPresetFolder().startAsProcess();
    });
}

void RockMachineEditor::askPresetName()
{
    nameDialog = std::make_unique<juce::AlertWindow> ("SAVE PRESET", "Name of your preset:", juce::MessageBoxIconType::NoIcon, this);
    nameDialog->setLookAndFeel (&menuLaf);
    nameDialog->addTextEditor ("name", proc.getPresetName(), {});
    nameDialog->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    nameDialog->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<RockMachineEditor> self (this);
    nameDialog->enterModalState (true, juce::ModalCallbackFunction::create ([this, self] (int r)
    {
        if (r == 1 && nameDialog != nullptr)
            proc.savePreset (nameDialog->getTextEditorContents ("name"));
        juce::MessageManager::callAsync ([safe = self]
        {
            if (safe != nullptr && safe->nameDialog != nullptr) { safe->nameDialog->setLookAndFeel (nullptr); safe->nameDialog.reset(); }
        });
    }), false);
}

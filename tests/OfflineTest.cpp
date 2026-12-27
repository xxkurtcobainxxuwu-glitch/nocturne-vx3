// Offline checks for Nocturne VX-3 (compressor, EQ, reverb, presets, editor).
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << "\n"; if (! ok) ++failures; }

static juce::AudioBuffer<float> makeGuitar (double sr, double seconds, double playSeconds = 1e9)
{
    const int n = (int) (sr * seconds);
    juce::AudioBuffer<float> b (2, n);
    b.clear();
    juce::Random rnd (42);
    const double notes[][3] = { { 82.41, 123.47, 164.81 }, { 110.0, 164.81, 220.0 }, { 98.0, 146.83, 196.0 }, { 329.63, 0, 0 }, { 392.0, 0, 0 } };
    for (int k = 0; k < 40; ++k)
    {
        const int start = (int) (k * 0.6 * sr);
        if (start > std::min ((double) n, playSeconds * sr)) break;
        for (double f : notes[k % 5])
        {
            if (f <= 0) continue;
            const int period = (int) (sr / f);
            std::vector<float> line ((size_t) period);
            for (auto& s : line) s = rnd.nextFloat() * 2.0f - 1.0f;
            int idx = 0;
            const int end = (int) std::min ((double) n, std::min (start + 1.2 * sr, playSeconds * sr));
            for (int i = start; i < end; ++i)
            {
                const int nxt = (idx + 1) % period;
                const float out = line[(size_t) idx];
                line[(size_t) idx] = 0.4985f * (line[(size_t) idx] + line[(size_t) nxt]);
                idx = nxt;
                b.addSample (0, i, out * 0.11f);
            }
        }
    }
    b.copyFrom (1, 0, b, 0, 0, n);
    return b;
}

static void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat fmt;
    if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (fmt.createWriterFor (os.get(), sr, 2, 24, {}, 0)))
        { os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
}

static void setP (RockMachineProcessor& p, int id, float v) { p.setParam (id, v); }

static void run (RockMachineProcessor& p, juce::AudioBuffer<float>& io, int block = 256)
{
    juce::MidiBuffer midi;
    for (int pos = 0; pos < io.getNumSamples(); pos += block)
    {
        const int len = juce::jmin (block, io.getNumSamples() - pos);
        juce::AudioBuffer<float> view (io.getArrayOfWritePointers(), 2, pos, len);
        p.processBlock (view, midi);
    }
}

static bool finiteAll (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false;
    return true;
}

static double rms (const juce::AudioBuffer<float>& b, int s0, int s1, int ch = 0)
{
    double a = 0; s1 = std::min (s1, b.getNumSamples());
    for (int i = s0; i < s1; ++i) a += (double) b.getSample (ch, i) * b.getSample (ch, i);
    return std::sqrt (a / std::max (1, s1 - s0));
}
static double dB (double x) { return 20.0 * std::log10 (std::max (x, 1e-12)); }

static std::unique_ptr<RockMachineProcessor> make (double sr, int preset = 0)
{
    auto p = std::make_unique<RockMachineProcessor>();
    p->setPlayConfigDetails (2, 2, sr, 256);
    p->loadFactoryPreset (preset);
    p->prepareToPlay (sr, 256);
    return p;
}

/** wet-only impulse response */
static juce::AudioBuffer<float> impulse (RockMachineProcessor& p, double sr, double seconds, float amp = 0.5f)
{
    juce::AudioBuffer<float> b (2, (int) (sr * seconds)); b.clear();
    // let the type / mode change settle (mute ramp) before the impulse
    juce::AudioBuffer<float> warm (2, (int) (sr * 0.1)); warm.clear(); run (p, warm);
    b.setSample (0, 0, amp); b.setSample (1, 0, amp);
    run (p, b);
    return b;
}

/** RT60 from the Schroeder backward integral (fit -5 .. -25 dB) */
static double rt60 (const juce::AudioBuffer<float>& b, double sr)
{
    const int n = b.getNumSamples();
    std::vector<double> e ((size_t) n);
    double acc = 0;
    for (int i = n - 1; i >= 0; --i) { acc += (double) b.getSample (0, i) * b.getSample (0, i) + (double) b.getSample (1, i) * b.getSample (1, i); e[(size_t) i] = acc; }
    const double e0 = e[0];
    int i5 = -1, i25 = -1;
    for (int i = 0; i < n; ++i)
    {
        const double d = 10.0 * std::log10 (std::max (e[(size_t) i] / e0, 1e-30));
        if (i5 < 0 && d <= -5.0) i5 = i;
        if (i25 < 0 && d <= -25.0) { i25 = i; break; }
    }
    if (i5 < 0 || i25 < 0) return -1;
    return (double) (i25 - i5) / sr * 3.0;
}

/** RT60 from the level envelope: time for the 50 ms rms to fall from 5 dB to 25 dB below its peak (x3) - robust to the hiss floor */
static double rtEnv (const juce::AudioBuffer<float>& b, double sr)
{
    const int w = (int) (0.05 * sr);
    std::vector<double> lv;
    for (int s0 = 0; s0 + w <= b.getNumSamples(); s0 += w / 2) lv.push_back (dB (rms (b, s0, s0 + w) + rms (b, s0, s0 + w, 1)));
    const auto pk = std::max_element (lv.begin(), lv.end());
    int i5 = -1, i25 = -1;
    for (auto it = pk; it != lv.end(); ++it)
    {
        if (i5 < 0 && *it <= *pk - 5.0) i5 = (int) (it - lv.begin());
        if (i25 < 0 && *it <= *pk - 25.0) { i25 = (int) (it - lv.begin()); break; }
    }
    if (i5 < 0 || i25 < 0) return -1;
    return (double) (i25 - i5) * (w / 2) / sr * 3.0;
}

static int onset (const juce::AudioBuffer<float>& b, float thr)
{
    for (int i = 0; i < b.getNumSamples(); ++i) if (std::abs (b.getSample (0, i)) > thr || std::abs (b.getSample (1, i)) > thr) return i;
    return -1;
}

/** energy ratio (dB) of band [f0,f1] vs [g0,g1] using a large FFT of the signal */
static double bandRatio (const juce::AudioBuffer<float>& b, double sr, double f0, double f1, double g0, double g1)
{
    const int order = 15, N = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> d ((size_t) (2 * N), 0.0f);
    const int s0 = (int) (0.05 * sr);
    for (int i = 0; i < N && s0 + i < b.getNumSamples(); ++i)
        d[(size_t) i] = b.getSample (0, s0 + i) * (0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * (float) i / (float) N));
    fft.performFrequencyOnlyForwardTransform (d.data());
    auto band = [&] (double a, double c) { double s = 0; for (int k = (int) (a / sr * N); k <= (int) (c / sr * N); ++k) s += (double) d[(size_t) k] * d[(size_t) k]; return s / std::max (1, (int) ((c - a) / sr * N)); };
    return 10.0 * std::log10 (std::max (band (f0, f1), 1e-30) / std::max (band (g0, g1), 1e-30));
}


static juce::AudioBuffer<float> sine (double sr, double f, double seconds, float amp)
{
    juce::AudioBuffer<float> b (2, (int) (sr * seconds));
    for (int i = 0; i < b.getNumSamples(); ++i) { const float v = amp * (float) std::sin (2.0 * juce::MathConstants<double>::pi * f * i / sr); b.setSample (0, i, v); b.setSample (1, i, v); }
    return b;
}
/** amplitude of frequency f (Goertzel) over [s0, s1) */
static double tone (const juce::AudioBuffer<float>& b, double sr, double f, int s0, int s1)
{
    const double w = 2.0 * juce::MathConstants<double>::pi * f / sr, c = 2.0 * std::cos (w);
    double q1 = 0, q2 = 0;
    for (int i = s0; i < s1; ++i) { const double q0 = c * q1 - q2 + b.getSample (0, i); q2 = q1; q1 = q0; }
    const double re = q1 - q2 * std::cos (w), im = q2 * std::sin (w);
    return 2.0 * std::sqrt (re * re + im * im) / (s1 - s0);
}
/** neutral setup: every stage transparent */
static void neutral (RockMachineProcessor& p)
{
    setP (p, P::peak, 0.0f); setP (p, P::compGain, 0.0f); setP (p, P::tube, 0.0f); setP (p, P::emphasis, 0.0f); setP (p, P::compMix, 1.0f); setP (p, P::limit, 0.0f);
    for (int b = 0; b < 7; ++b) setP (p, P::eq60 + b, 0.0f);
    setP (p, P::color, 0.0f); setP (p, P::revMix, 0.0f); setP (p, P::duck, 0.0f); setP (p, P::width, 0.5f); setP (p, P::mode, 0.0f);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/vx");
    outDir.createDirectory();
    const juce::String what = argc > 2 ? argv[2] : "all";
    const double sr = 48000.0;

    if (what == "all" || what == "audio")
    {
        std::cout << "== factory programs ==\n";
        auto gtr = makeGuitar (sr, 6.0, 4.0);
        const double dry = dB (rms (gtr, (int) (0.5 * sr), (int) (4.0 * sr)));
        const auto& pr = getFactoryPresets();
        for (int k = 0; k < (int) pr.size(); ++k)
        {
            auto p = make (sr, k);
            juce::AudioBuffer<float> io; io.makeCopyOf (gtr); run (*p, io);
            const double lv = dB (rms (io, (int) (0.5 * sr), (int) (4.0 * sr))) - dry;
            const float pk = io.getMagnitude (0, io.getNumSamples());
            std::cout << "  " << juce::String (pr[(size_t) k].name).paddedRight (' ', 22) << " level " << juce::String (lv, 1) << " dB  peak " << juce::String (pk, 2) << "\n";
            check (finiteAll (io) && pk < 1.9f && lv > -6.0 && lv < 9.0, juce::String (pr[(size_t) k].name) + " finite / bounded / sane level");
            if (k == 0 || k == 5 || k == 8 || k == 15 || k == 19 || k == 24) writeWav (outDir.getChildFile ("prog_" + juce::String (k + 1) + ".wav"), io, sr);
        }
    }

    if (what == "all" || what == "neutral")
    {
        std::cout << "== everything neutral = transparent ==\n";
        auto p = make (sr, 0); neutral (*p);
        auto g = makeGuitar (sr, 3.0); juce::AudioBuffer<float> ref; ref.makeCopyOf (g);
        run (*p, g);
        double err = 0; for (int i = (int) (0.2 * sr); i < g.getNumSamples(); ++i) err = std::max (err, (double) std::abs (g.getSample (0, i) - ref.getSample (0, i)));
        std::cout << "  max difference " << err << "\n";
        check (err < 2e-3, "neutral settings leave the guitar untouched");
        auto q = make (sr, 0); setP (*q, P::power, 0.0f);
        auto h = makeGuitar (sr, 2.0); juce::AudioBuffer<float> r2; r2.makeCopyOf (h);
        run (*q, h);
        double e2 = 0; for (int i = (int) (0.1 * sr); i < h.getNumSamples(); ++i) e2 = std::max (e2, (double) std::abs (h.getSample (0, i) - r2.getSample (0, i)));
        check (e2 == 0.0, "POWER off = input untouched");
    }

    if (what == "all" || what == "comp")
    {
        std::cout << "== optical compressor ==\n";
        auto gr = [&] (float peak, bool lim, float emph, double f)
        {
            auto p = make (sr, 0); neutral (*p); setP (*p, P::peak, peak); setP (*p, P::limit, lim ? 1.0f : 0.0f); setP (*p, P::emphasis, emph);
            auto b = sine (sr, f, 2.0, 0.3f); run (*p, b);
            return dB (tone (b, sr, f, (int) (1.5 * sr), (int) (2.0 * sr))) - dB (0.3);
        };
        const double g0 = gr (0.0f, false, 0, 1000), g5 = gr (0.5f, false, 0, 1000), g8 = gr (0.8f, false, 0, 1000), l8 = gr (0.8f, true, 0, 1000);
        std::cout << "  1 kHz -10.5 dBFS: peak 0 -> " << juce::String (g0, 1) << " dB, 5 -> " << juce::String (g5, 1) << ", 8 -> " << juce::String (g8, 1) << ", 8 LIMIT -> " << juce::String (l8, 1) << "\n";
        check (std::abs (g0) < 0.5 && g5 < -2.0 && g8 < g5 - 3.0 && l8 < g8 - 1.0, "PEAK REDUCTION and LIMIT increase the compression");
        const double lowsHi = gr (0.6f, false, 1.0f, 100), lowsLo = gr (0.6f, false, -1.0f, 100);
        std::cout << "  100 Hz: EMPHASIS highs " << juce::String (lowsHi, 1) << " dB, lows " << juce::String (lowsLo, 1) << " dB\n";
        check (lowsLo < lowsHi - 3.0, "EMPHASIS: towards LOWS the compressor reacts more to bass");
        // tube: 2nd harmonic
        double h2[2];
        for (int t = 0; t < 2; ++t)
        {
            auto p = make (sr, 0); neutral (*p); setP (*p, P::tube, t ? 0.9f : 0.0f);
            auto b = sine (sr, 500, 1.0, 0.4f); run (*p, b);
            h2[t] = dB (tone (b, sr, 1000, (int) (0.5 * sr), (int) sr)) - dB (tone (b, sr, 500, (int) (0.5 * sr), (int) sr));
        }
        std::cout << "  2nd harmonic: TUBE 0 -> " << juce::String (h2[0], 1) << " dB, TUBE 9 -> " << juce::String (h2[1], 1) << " dB\n";
        check (h2[1] > -40.0 && h2[0] < -80.0, "TUBE adds even harmonics");
        // parallel mix keeps the transient
        auto p = make (sr, 0); neutral (*p); setP (*p, P::peak, 0.9f); setP (*p, P::compMix, 0.5f);
        auto b = sine (sr, 1000, 2.0, 0.3f); run (*p, b);
        const double half = dB (tone (b, sr, 1000, (int) (1.5 * sr), (int) (2.0 * sr))) - dB (0.3);
        std::cout << "  MIX 50 % with heavy compression: " << juce::String (half, 1) << " dB\n";
        check (half > gr (0.9f, false, 0, 1000) + 2.0, "MIX blends the direct sound back in");
    }

    if (what == "all" || what == "eq")
    {
        std::cout << "== EQ ==\n";
        const double fr[7] = { 60, 150, 400, 1000, 2500, 6000, 12000 };
        for (int b = 0; b < 7; ++b)
        {
            auto p = make (sr, 0); neutral (*p); setP (*p, P::eq60 + b, 12.0f);
            auto s = sine (sr, fr[b], 1.0, 0.05f); run (*p, s);
            const double g = dB (tone (s, sr, fr[b], (int) (0.5 * sr), (int) sr)) - dB (0.05);
            std::cout << "  +12 dB at " << fr[b] << " Hz -> " << juce::String (g, 1) << " dB\n";
            check (g > 8.0 && g < 13.0, "band " + juce::String (fr[b]) + " Hz");
        }
        double nb[2];
        for (int c = 0; c < 2; ++c)
        {
            auto p = make (sr, 0); neutral (*p); setP (*p, P::eq1k, 12.0f); setP (*p, P::color, (float) c);
            auto s = sine (sr, 2000, 1.0, 0.05f); run (*p, s);
            nb[c] = dB (tone (s, sr, 2000, (int) (0.5 * sr), (int) sr)) - dB (0.05);
        }
        std::cout << "  1 kHz boost seen at 2 kHz: COLOR 0 -> " << juce::String (nb[0], 1) << " dB, COLOR 10 -> " << juce::String (nb[1], 1) << " dB\n";
        check (nb[1] > nb[0] + 2.0, "COLOR widens the curves (passive character)");
    }

    if (what == "all" || what == "colour")
    {
        std::cout << "== how much each colour control does ==\n";
        auto sineThrough = [&] (std::function<void (RockMachineProcessor&)> setup, double f, float amp, double& h2, double& h3)
        {
            auto p = make (sr, 0); neutral (*p); setup (*p);
            auto b = sine (sr, f, 1.5, amp); run (*p, b);
            const int a0 = (int) (1.0 * sr), a1 = (int) (1.5 * sr);
            const double f1 = tone (b, sr, f, a0, a1);
            h2 = dB (tone (b, sr, 2 * f, a0, a1)) - dB (f1); h3 = dB (tone (b, sr, 3 * f, a0, a1)) - dB (f1);
            return dB (f1) - dB (amp);
        };
        double h2, h3;
        // TONE (reverb colour): treble / bass balance of the wet signal
        auto tilt = [&] (float tn)
        {
            auto p = make (sr, 0); neutral (*p); setP (*p, P::revMix, 1.0f); setP (*p, P::tone, tn); setP (*p, P::type, 0.0f);
            auto ir = impulse (*p, sr, 1.5);
            return bandRatio (ir, sr, 3000, 9000, 200, 800);
        };
        const double t0 = tilt (0.0f), t5 = tilt (0.5f), t10 = tilt (1.0f);
        std::cout << "  reverb treble vs bass: TONE 0 -> " << juce::String (t0, 1) << " dB, 5 -> " << juce::String (t5, 1) << " dB, 10 -> " << juce::String (t10, 1) << " dB\n";
        check (t10 - t0 > 25.0, "TONE changes the colour of the reverb a lot (dark <-> bright)");
        // COLOR
        const double c0lo = sineThrough ([] (auto& p) { setP (p, P::color, 0.0f); }, 100, 0.3f, h2, h3);
        const double c1lo = sineThrough ([] (auto& p) { setP (p, P::color, 1.0f); }, 100, 0.3f, h2, h3);
        const double c1h3 = h3;
        const double c0hi = sineThrough ([] (auto& p) { setP (p, P::color, 0.0f); }, 9000, 0.1f, h2, h3);
        const double c1hi = sineThrough ([] (auto& p) { setP (p, P::color, 1.0f); }, 9000, 0.1f, h2, h3);
        std::cout << "  COLOR 10: 100 Hz " << juce::String (c1lo - c0lo, 1) << " dB, 9 kHz " << juce::String (c1hi - c0hi, 1) << " dB, 3rd harmonic at 100 Hz " << juce::String (c1h3, 1) << " dB\n";
        check (c1lo - c0lo > 2.0 && c1hi - c0hi < -3.0 && c1h3 > -40.0, "COLOR: more weight, rounder top, audible iron saturation");
        // TUBE
        sineThrough ([] (auto& p) { setP (p, P::tube, 0.5f); }, 220, 0.25f, h2, h3); const double t5h2 = h2;
        const double tb = sineThrough ([] (auto& p) { setP (p, P::tube, 1.0f); }, 220, 0.25f, h2, h3);
        std::cout << "  TUBE 5: 2nd harmonic " << juce::String (t5h2, 1) << " dB ; TUBE 10: 2nd " << juce::String (h2, 1) << " dB, 3rd " << juce::String (h3, 1) << " dB, level " << juce::String (tb, 1) << " dB\n";
        check (t5h2 > -26.0 && h2 > -12.0, "TUBE: clearly audible warmth from half way");
        // EMPHASIS (comp idle: the tone shift alone)
        const double e0 = sineThrough ([] (auto& p) { setP (p, P::emphasis, 0.0f); }, 6000, 0.1f, h2, h3);
        const double eH = sineThrough ([] (auto& p) { setP (p, P::emphasis, 1.0f); }, 6000, 0.1f, h2, h3);
        const double e0l = sineThrough ([] (auto& p) { setP (p, P::emphasis, 0.0f); }, 150, 0.1f, h2, h3);
        const double eL = sineThrough ([] (auto& p) { setP (p, P::emphasis, -1.0f); }, 150, 0.1f, h2, h3);
        std::cout << "  EMPHASIS HIGHS: 6 kHz " << juce::String (eH - e0, 1) << " dB ; LOWS: 150 Hz " << juce::String (eL - e0l, 1) << " dB\n";
        check (eH - e0 < -3.0 && eL - e0l > 2.5, "EMPHASIS is heard even before the compressor works");
        // TAPE mode
        const double tp = sineThrough ([] (auto& p) { setP (p, P::mode, 2.0f); }, 1000, 0.3f, h2, h3);
        std::cout << "  TAPE: 1 kHz level " << juce::String (tp, 1) << " dB, 2nd " << juce::String (h2, 1) << " dB, 3rd " << juce::String (h3, 1) << " dB\n";
        check (std::abs (tp) < 2.0 && h3 > -40.0 && h2 > -50.0, "TAPE: level matched, soft saturation");
        const double t12 = sineThrough ([] (auto& p) { setP (p, P::mode, 2.0f); }, 12000, 0.05f, h2, h3);
        const double t80 = sineThrough ([] (auto& p) { setP (p, P::mode, 2.0f); }, 85, 0.05f, h2, h3);
        std::cout << "  TAPE: 85 Hz " << juce::String (t80, 1) << " dB (head bump), 12 kHz " << juce::String (t12, 1) << " dB\n";
        check (t80 > 1.5 && t12 < -4.0, "TAPE: head bump and rolled-off top");
        // no grit: a guitar through TAPE must not gain energy above 14 kHz (the old DIRTY crusher did)
        auto pg = make (sr, 0); neutral (*pg); setP (*pg, P::mode, 2.0f); setP (*pg, P::revMix, 0.35f);
        auto g = makeGuitar (sr, 3.0); juce::AudioBuffer<float> g0; g0.makeCopyOf (g); run (*pg, g);
        const double grit = bandRatio (g, sr, 14000, 20000, 200, 2000) - bandRatio (g0, sr, 14000, 20000, 200, 2000);
        std::cout << "  TAPE: change of the 14-20 kHz content on guitar " << juce::String (grit, 1) << " dB\n";
        check (grit < 0.0, "TAPE adds no fizz / crackle on top");
        writeWav (outDir.getChildFile ("tape_guitar.wav"), g, sr);
    }

    if (what == "all" || what == "space")
    {
        std::cout << "== SPACE ==\n";
        // width 0 = mono reverb
        {
            auto p = make (sr, 0); neutral (*p); setP (*p, P::revMix, 1.0f); setP (*p, P::width, 0.0f);
            auto g = makeGuitar (sr, 3.0); run (*p, g);
            double d = 0; for (int i = (int) (0.1 * sr); i < g.getNumSamples(); ++i) d = std::max (d, (double) std::abs (g.getSample (0, i) - g.getSample (1, i)));
            check (d < 1e-5, "WIDTH 0 = mono reverb");
        }
        // duck: reverb quieter while playing
        double lv[2];
        for (int k = 0; k < 2; ++k)
        {
            auto p = make (sr, 0); neutral (*p); setP (*p, P::revMix, 1.0f); setP (*p, P::duck, k ? 1.0f : 0.0f);
            auto g = makeGuitar (sr, 4.0); run (*p, g);
            lv[k] = dB (rms (g, (int) (1.0 * sr), (int) (3.5 * sr)));
        }
        std::cout << "  reverb while playing: DUCK 0 -> " << juce::String (lv[0], 1) << " dB, DUCK 100 % -> " << juce::String (lv[1], 1) << " dB\n";
        check (lv[1] < lv[0] - 6.0, "DUCK pushes the reverb back while playing");
        // silence after the tail
        {
            auto p = make (sr, 0);
            auto g = makeGuitar (sr, 16.0, 2.0); run (*p, g);
            const double t = rms (g, (int) (15.0 * sr), (int) (16.0 * sr));
            std::cout << "  last second rms " << t << "\n";
            check (t < 1e-7, "silent after the tail");
        }
    }

    if (what == "all" || what == "bench")
    {
        for (int m = 0; m < 3; ++m)
        {
            auto p = make (sr, 0); setP (*p, P::mode, (float) m); setP (*p, P::tube, 0.6f); setP (*p, P::color, 0.6f); setP (*p, P::peak, 0.5f);
            auto g = makeGuitar (sr, 60.0);
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            run (*p, g);
            const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
            std::cout << "  CPU " << Choices::modes[m] << ": " << juce::String (ms / 600.0, 2) << " % of one core\n";
            check (ms / 600.0 < 6.0, "CPU under 6 %");
        }
    }

    if (what == "all" || what == "ui")
    {
        auto p = make (sr, 0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        juce::PNGImageFormat png;
        auto snap = [&] (const char* name, float scale)
        {
            if (auto* e = dynamic_cast<RockMachineEditor*> (ed.get())) e->refreshNow();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
            auto f = outDir.getChildFile (name); f.deleteFile();
            if (auto os = std::unique_ptr<juce::FileOutputStream> (f.createOutputStream())) png.writeImageToStream (img, *os);
        };
        auto g = makeGuitar (sr, 1.0); setP (*p, P::peak, 0.7f); run (*p, g);
        for (int i = 0; i < 20; ++i) if (auto* e = dynamic_cast<RockMachineEditor*> (ed.get())) e->refreshNow();
        snap ("editor.png", 1.0f);
        { const auto w0 = ed->getWidth(), h0 = ed->getHeight();
          ed->setSize ((int) lay::W * 2, (int) lay::totalH * 2);                 // largest default size: the photo is 1:1 there
          snap ("editor_2x.png", 1.0f); ed->setSize (w0, h0); }
        setP (*p, P::mode, 2.0f); setP (*p, P::limit, 1.0f); setP (*p, P::power, 0.0f); setP (*p, P::eq1k, 8.0f);
        snap ("editor_alt.png", 1.0f);
        std::cout << "== editor " << ed->getWidth() << "x" << ed->getHeight() << "\n";
    }

    std::cout << (failures == 0 ? "ALL OK\n" : juce::String (failures) + " FAILURE(S)\n");
    return failures == 0 ? 0 : 1;
}

#include "Parameters.h"

using APF = juce::AudioParameterFloat;
using Range = juce::NormalisableRange<float>;
using Attr = juce::AudioParameterFloatAttributes;

namespace
{
    juce::ParameterID pid (int id) { return { P::idStr (id), 1 }; }
    std::unique_ptr<APF> pct (int id, const juce::String& name, float def)
    {
        return std::make_unique<APF> (pid (id), name, Range (0.0f, 1.0f, 0.001f), def,
            Attr().withLabel ("%")
                .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
                .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; }));
    }
    std::unique_ptr<APF> dial (int id, const juce::String& name, float def)      // 0..10 like a printed dial
    {
        return std::make_unique<APF> (pid (id), name, Range (0.0f, 1.0f, 0.001f), def,
            Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v * 10.0f, 1); })
                  .withValueFromStringFunction ([] (const juce::String& s) { return juce::jlimit (0.0f, 1.0f, s.getFloatValue() / 10.0f); }));
    }
    std::unique_ptr<APF> dB (int id, const juce::String& name, float lo, float hi, float def)
    {
        return std::make_unique<APF> (pid (id), name, Range (lo, hi, 0.1f), def,
            Attr().withLabel ("dB")
                .withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB"; })
                .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue(); }));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    // ---- COMP ----
    p.push_back (dial (P::peak, "Peak Reduction", 0.30f));
    p.push_back (dB (P::compGain, "Comp Gain", -12.0f, 24.0f, 0.0f));
    p.push_back (dial (P::tube, "Tube", 0.30f));
    p.push_back (std::make_unique<APF> (pid (P::emphasis), "Emphasis", Range (-1.0f, 1.0f, 0.01f), 0.0f,
        Attr().withStringFromValueFunction ([] (float v, int) { return std::abs (v) < 0.02f ? juce::String ("FLAT") : (v < 0 ? "LOWS " : "HIGHS ") + juce::String (juce::roundToInt (std::abs (v) * 100.0f)) + " %"; })
              .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; })));
    p.push_back (pct (P::compMix, "Comp Mix", 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid (P::limit), "Limit", false));
    // ---- EQ ----
    const char* bands[] = { "EQ 60 Hz", "EQ 150 Hz", "EQ 400 Hz", "EQ 1 kHz", "EQ 2.5 kHz", "EQ 6 kHz", "EQ 12 kHz" };
    for (int b = 0; b < 7; ++b) p.push_back (dB (P::eq60 + b, bands[b], -12.0f, 12.0f, 0.0f));
    p.push_back (dial (P::color, "EQ Color", 0.35f));
    // ---- SPACE ----
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid (P::type), "Reverb Type", Choices::types, 0));
    {
        Range r (0.3f, 99.0f, 0.01f); r.setSkewForCentre (3.0f);
        p.push_back (std::make_unique<APF> (pid (P::time), "Time", r, 2.6f,
            Attr().withLabel ("s")
                .withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? juce::String (v, 1) + " s" : juce::String (juce::roundToInt (v)) + " s"; })
                .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue(); })));
    }
    p.push_back (pct (P::predelay, "Pre-Delay", 0.30f));
    p.push_back (dial (P::tone, "Tone", 0.55f));
    p.push_back (pct (P::revMix, "Reverb Mix", 0.25f));
    {
        Range r (20.0f, 800.0f, 1.0f); r.setSkewForCentre (120.0f);
        p.push_back (std::make_unique<APF> (pid (P::lowcut), "Reverb Low Cut", r, 90.0f,
            Attr().withLabel ("Hz")
                .withStringFromValueFunction ([] (float v, int) { return v <= 20.5f ? juce::String ("OFF") : juce::String (juce::roundToInt (v)) + " Hz"; })
                .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue(); })));
    }
    p.push_back (pct (P::width, "Width", 0.5f));
    p.push_back (pct (P::duck, "Duck", 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid (P::mode), "Space Mode", Choices::modes, 0));
    p.push_back (dB (P::outGain, "Output", -24.0f, 12.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid (P::power), "Power", true));
    return { p.begin(), p.end() };
}

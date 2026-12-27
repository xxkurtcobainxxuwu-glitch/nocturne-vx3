#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "DSP/Nocturne.h"
#include "DSP/Tone.h"

class RockMachineProcessor : public juce::AudioProcessor
{
public:
    static int coreModeFor (int m) { return m == 2 ? n85::Original : m; }   // TAPE = vintage engine + tape deck
    RockMachineProcessor();
    ~RockMachineProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Nocturne VX-3"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return juce::jmax (0, currentPreset); }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // presets
    void loadFactoryPreset (int index);
    bool savePreset (const juce::String& name);
    bool loadPresetFromFile (const juce::File&);
    juce::String getPresetName() const { return apvts.state.getProperty ("presetName", "INIT").toString(); }
    static juce::File userPresetFolder();
    juce::Array<juce::File> userPresets() const;
    juce::File currentUserPreset() const { return juce::File (apvts.state.getProperty ("presetFile", "").toString()); }
    int programNumber() const;
    void stepProgram (int delta);

    float param (int id) const { return params[(size_t) id]->load(); }
    void setParam (int id, float plain);

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> grMeter { 0.0f };       // compressor gain reduction (dB), for the needle

    /** reverb "size" follows TIME (and is the gate length for GATE / REVERSE) */
    static float sizeFromTime (float t) { return juce::jlimit (0.2f, 0.95f, 0.45f + 0.22f * std::log10 (juce::jmax (0.3f, t) / 2.0f)); }

private:
    std::array<std::atomic<float>*, P::NumParams> params {};
    vx::Opto opto;
    vx::ColorEq eq;
    n85::Machine machine;
    vx::Tape tape;
    std::array<vx::Bq, 2> toneLP, toneHi, toneLo;
    float lastTone = -1.0f, tapeAmt = 0.0f, tapeStep = 0.001f;
    double sr = 44100.0;
    int coreType = 0, coreMode = 0;
    float fade = 1.0f, fadeStep = 0.001f;
    float on = 1.0f, onStep = 0.001f;
    double duckEnv = 0.0, duckAtt = 0.01, duckRel = 0.001;
    juce::SmoothedValue<float> outG, dryG, wetG, widthS, duckS;
    juce::AudioBuffer<float> work;
    int currentPreset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RockMachineProcessor)
};

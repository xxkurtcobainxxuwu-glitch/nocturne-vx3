#pragma once
#include "PluginProcessor.h"
#include "UI/VX.h"

class RockMachineEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RockMachineEditor (RockMachineProcessor&);
    ~RockMachineEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshNow() { timerCallback(); }
private:
    void timerCallback() override;
    void showProgramMenu();
    void askPresetName();

    struct Content : public juce::Component
    {
        explicit Content (RockMachineEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override;
        RockMachineEditor& ed;
    };

    RockMachineProcessor& proc;
    juce::Image bg;
    Content content { *this };
    vxui::ValuePopup popup;
    std::vector<std::unique_ptr<vxui::PhotoKnob>> knobs;
    std::vector<std::unique_ptr<vxui::Fader>> faders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> atts;
    std::unique_ptr<vxui::Toggle> limit;
    vxui::ModeSwitch modeSw;
    vxui::Rocker power;
    vxui::Vfd vfd;
    vxui::VuMeter vu;
    std::unique_ptr<vxui::Key> progKey, saveKey;
    std::unique_ptr<juce::AlertWindow> nameDialog;
    juce::TooltipWindow tips { this, 700 };
    juce::LookAndFeel_V4 menuLaf;

    std::array<float, P::NumParams> last {};
    int touched = -1;
    juce::String descText;
    double descUntil = 0.0;
    double touchedUntil = 0.0;
    juce::String shownPreset;
    int progNum = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RockMachineEditor)
};

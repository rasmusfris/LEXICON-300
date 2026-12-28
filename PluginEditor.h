#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class LexiconWheelLookAndFeel : public juce::LookAndFeel_V4 {
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override;
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool hi, bool down) override;
};

class ContemPlate300AudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ContemPlate300AudioProcessorEditor (ContemPlate300AudioProcessor&);
    ~ContemPlate300AudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
private:
    void timerCallback() override;
    void rebuildPresetMenu();
    void promptSavePreset();
    void selectPageAndSlot (int page, int slot);
    void syncNameBufferFromProgram();
    void stepNameChar (int delta);
    juce::String formatParamValue (const juce::String& id, float val) const;

    ContemPlate300AudioProcessor& audioProcessor;
    LexiconWheelLookAndFeel wheelLnf;
    int currentPage = 0, selectedSlot = 0;
    float dragStartVal = 0.0f;
    juce::String editNameBuf { "LARGE HALL  " };
    int nameCursor = 0;
    double lastWheelCharVal = 0.5;
    int lastSyncedProg = -1;

    juce::Slider softKnob, inLvlKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inLvlAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> softKnobAttachment;
    std::array<juce::TextButton, 8> softKeys;
    juce::TextButton pageUpBtn { "PAGE -" }, pageDownBtn { "PAGE +" }, linkBtn { "LINK" };
    juce::TextButton killDryBtn { "KILL DRY" }, storeBtn { "STORE" }, mixLockBtn { "MIX LCK" };
    juce::ComboBox presetBox;
    float meterL = 0.0f, meterR = 0.0f, peakHoldL = 0.0f, peakHoldR = 0.0f;
    int holdFramesL = 0, holdFramesR = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContemPlate300AudioProcessorEditor)
};

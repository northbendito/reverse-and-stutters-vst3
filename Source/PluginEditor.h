C++
#pragma once
#include "PluginProcessor.h"

class ReverseAndStuttersAudioProcessorEditor : public juce::AudioProcessorEditor,
                                                private juce::Timer
{
public:
    explicit ReverseAndStuttersAudioProcessorEditor(ReverseAndStuttersAudioProcessor&);
    ~ReverseAndStuttersAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& text);

    ReverseAndStuttersAudioProcessor& audioProcessor;

    juce::ComboBox modeBox, rateBox, revLenBox;
    juce::TextButton captureBtn { "CAPTURE" };
    juce::TextButton previewBtn { "PREVIEW" };
    juce::TextButton dragBtn { "DRAG TO DAW" };

    juce::ToggleButton phoneBtn { "PHONE" };
    juce::ToggleButton lowCutBtn { "LOW CUT" };

    juce::Slider repeatsSlider, buildSlider, gateSlider, fadeInSlider, filterSlider;
    juce::Slider panSlider, pitchSlider, swellSlider, outputSlider;

    juce::Label repeatsLbl, buildLbl, gateLbl, fadeInLbl, filterLbl;
    juce::Label panLbl, pitchLbl, swellLbl, outputLbl, infoLbl;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboAttachment> modeAtt, rateAtt, revLenAtt;
    std::unique_ptr<ButtonAttachment> phoneAtt, lowCutAtt;
    std::unique_ptr<SliderAttachment> repeatsAtt, buildAtt, gateAtt, fadeInAtt, filterAtt;
    std::unique_ptr<SliderAttachment> panAtt, pitchAtt, swellAtt, outputAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReverseAndStuttersAudioProcessorEditor)
};

#include "PluginProcessor.h"
#include "PluginEditor.h"

ReverseAndStuttersAudioProcessorEditor::ReverseAndStuttersAudioProcessorEditor (ReverseAndStuttersAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (520, 300);

    setupSlider (reverseMixSlider, reverseMixLabel, "Rev Mix", "%");
    setupSlider (reverseLengthSlider, reverseLengthLabel, "Rev Length", " ms");
    setupSlider (stutterRateSlider, stutterRateLabel, "Stutter Rate", " Hz");
    setupSlider (stutterMixSlider, stutterMixLabel, "Stutter Mix", "%");

    reverseMixSlider.setRange (0.0, 100.0, 1.0);
    reverseLengthSlider.setRange (50.0, 1000.0, 1.0);
    stutterRateSlider.setRange (1.0, 32.0, 0.1);
    stutterMixSlider.setRange (0.0, 100.0, 1.0);

    stutterGateButton.setButtonText ("Gate Env");
    stutterGateButton.setClickingTogglesState (true);
    addAndMakeVisible (stutterGateButton);

    reverseMixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, "reverseMix", reverseMixSlider);

    reverseLengthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, "reverseLength", reverseLengthSlider);

    stutterRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, "stutterRate", stutterRateSlider);

    stutterMixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, "stutterMix", stutterMixSlider);

    stutterGateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, "stutterGate", stutterGateButton);
}

ReverseAndStuttersAudioProcessorEditor::~ReverseAndStuttersAudioProcessorEditor()
{
}

void ReverseAndStuttersAudioProcessorEditor::setupSlider (juce::Slider& slider,
                                                        juce::Label& label,
                                                        const juce::String& labelText,
                                                        const juce::String& suffix)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 20);
    slider.setTextValueSuffix (suffix);
    addAndMakeVisible (slider);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void ReverseAndStuttersAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff14161c));

    g.setColour (juce::Colour (0xff232733));
    g.fillRoundedRectangle (16.0f, 52.0f, static_cast<float> (getWidth() - 32), 110.0f, 8.0f);
    g.fillRoundedRectangle (16.0f, 174.0f, static_cast<float> (getWidth() - 32), 110.0f, 8.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("REVERSE & STUTTERS", 16, 12, getWidth() - 32, 30, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff9aa4b2));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("REVERSE", 28, 56, 120, 20, juce::Justification::centredLeft);
    g.drawText ("STUTTERS", 28, 178, 120, 20, juce::Justification::centredLeft);
}

void ReverseAndStuttersAudioProcessorEditor::resized()
{
    const int marginX = 28;
    const int knobW = 110;
    const int knobH = 82;

    reverseMixLabel.setBounds (marginX, 74, knobW, 18);
    reverseMixSlider.setBounds (marginX, 92, knobW, knobH);

    reverseLengthLabel.setBounds (marginX + 135, 74, knobW, 18);
    reverseLengthSlider.setBounds (marginX + 135, 92, knobW, knobH);

    stutterRateLabel.setBounds (marginX, 196, knobW, 18);
    stutterRateSlider.setBounds (marginX, 214, knobW, knobH);

    stutterMixLabel.setBounds (marginX + 135, 196, knobW, 18);
    stutterMixSlider.setBounds (marginX + 135, 214, knobW, knobH);

    stutterGateButton.setBounds (getWidth() - 155, 224, 112, 34);
}

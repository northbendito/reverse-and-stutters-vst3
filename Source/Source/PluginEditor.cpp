#include "PluginProcessor.h"
#include "PluginEditor.h"

ReverseAndStuttersAudioProcessorEditor::ReverseAndStuttersAudioProcessorEditor(ReverseAndStuttersAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(760, 520);

    addAndMakeVisible(captureBtn);
    addAndMakeVisible(previewBtn);
    addAndMakeVisible(dragBtn);

    addAndMakeVisible(modeBox);
    modeBox.addItemList({ "REVERSE", "STUTTERS" }, 1);

    addAndMakeVisible(rateBox);
    rateBox.addItemList({ "1/4", "1/8", "1/16", "1/32" }, 1);

    addAndMakeVisible(revLenBox);
    revLenBox.addItemList({ "REV 1/4", "REV 1/2", "REV 1 BAR" }, 1);

    addAndMakeVisible(phoneBtn);
    addAndMakeVisible(lowCutBtn);

    setupSlider(repeatsSlider, repeatsLbl, "REPEATS");
    setupSlider(buildSlider, buildLbl, "BUILD");
    setupSlider(gateSlider, gateLbl, "GATE");
    setupSlider(fadeInSlider, fadeInLbl, "FADE IN");
    setupSlider(filterSlider, filterLbl, "FILTER");
    setupSlider(panSlider, panLbl, "PAN");
    setupSlider(pitchSlider, pitchLbl, "PITCH");
    setupSlider(swellSlider, swellLbl, "SWELL");
    setupSlider(outputSlider, outputLbl, "OUTPUT");

    infoLbl.setText("BPM: 140 | LISTO PARA CAPTURAR", juce::dontSendNotification);
    infoLbl.setJustificationType(juce::Justification::centred);
    infoLbl.setColour(juce::Label::textColourId, juce::Colours::black);
    addAndMakeVisible(infoLbl);

    auto& apvts = audioProcessor.apvts;
    modeAtt = std::make_unique<ComboAttachment>(apvts, "mode", modeBox);
    rateAtt = std::make_unique<ComboAttachment>(apvts, "rate", rateBox);
    revLenAtt = std::make_unique<ComboAttachment>(apvts, "revLength", revLenBox);

    phoneAtt = std::make_unique<ButtonAttachment>(apvts, "phone", phoneBtn);
    lowCutAtt = std::make_unique<ButtonAttachment>(apvts, "lowCut", lowCutBtn);

    repeatsAtt = std::make_unique<SliderAttachment>(apvts, "repeats", repeatsSlider);
    buildAtt = std::make_unique<SliderAttachment>(apvts, "build", buildSlider);
    gateAtt = std::make_unique<SliderAttachment>(apvts, "gate", gateSlider);
    fadeInAtt = std::make_unique<SliderAttachment>(apvts, "fadeIn", fadeInSlider);
    filterAtt = std::make_unique<SliderAttachment>(apvts, "filter", filterSlider);
    panAtt = std::make_unique<SliderAttachment>(apvts, "pan", panSlider);
    pitchAtt = std::make_unique<SliderAttachment>(apvts, "pitch", pitchSlider);
    swellAtt = std::make_unique<SliderAttachment>(apvts, "swell", swellSlider);
    outputAtt = std::make_unique<SliderAttachment>(apvts, "output", outputSlider);

    captureBtn.onClick = [this]()
    {
        if (!audioProcessor.isCapturing())
        {
            audioProcessor.startCapture();
            captureBtn.setButtonText("STOP CAPTURE");
        }
        else
        {
            audioProcessor.stopCaptureAndRender();
            captureBtn.setButtonText("CAPTURE");
        }
    };

    previewBtn.onClick = [this]()
    {
        audioProcessor.triggerPreview();
    };

    dragBtn.onClick = [this]()
    {
        auto file = audioProcessor.exportTempWavForDrag();
        if (file.existsAsFile())
        {
            juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false);
        }
    };

    startTimerHz(15);
}

ReverseAndStuttersAudioProcessorEditor::~ReverseAndStuttersAudioProcessorEditor()
{
    stopTimer();
}

void ReverseAndStuttersAudioProcessorEditor::setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xfff5c400));
    slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff181818));
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colours::black);
    label.setFont(juce::Font(12.0f, juce::Font::bold));
    addAndMakeVisible(label);
}

void ReverseAndStuttersAudioProcessorEditor::timerCallback()
{
    if (!audioProcessor.isCapturing() && captureBtn.getButtonText() != "CAPTURE")
        captureBtn.setButtonText("CAPTURE");

    juce::String estado = audioProcessor.isCapturing()
        ? "GRABANDO AUDIO..."
        : (audioProcessor.hasCapturedAudio() ? "AUDIO LISTO" : "SIN CAPTURA");

    infoLbl.setText("BPM: " + juce::String(audioProcessor.getCurrentBpm(), 1) + "  |  " + estado,
                  juce::dontSendNotification);
}

void ReverseAndStuttersAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xfff7df5e));

    g.setColour(juce::Colours::black);
    g.setFont(juce::Font(24.0f, juce::Font::bold));
    g.drawText("REVERSE & STUTTERS", 20, 12, 320, 32, juce::Justification::centredLeft);
}

void ReverseAndStuttersAudioProcessorEditor::resized()
{
    int margin = 20;
    modeBox.setBounds(getWidth() - 180, 16, 160, 28);
    infoLbl.setBounds(margin, 50, getWidth() - 2 * margin, 22);

    int btnY = 80;
    int btnW = (getWidth() - 4 * margin) / 3;
    captureBtn.setBounds(margin, btnY, btnW, 38);
    previewBtn.setBounds(margin + btnW + margin, btnY, btnW, 38);
    dragBtn.setBounds(margin + 2 * (btnW + margin), btnY, btnW, 38);

    rateBox.setBounds(margin, 135, 110, 28);
    revLenBox.setBounds(145, 135, 120, 28);
    phoneBtn.setBounds(285, 135, 95, 28);
    lowCutBtn.setBounds(390, 135, 110, 28);

    auto placeKnob = [&](juce::Slider& s, juce::Label& l, int x, int y)
    {
        l.setBounds(x, y, 105, 18);
        s.setBounds(x, y + 18, 105, 92);
    };

    placeKnob(repeatsSlider, repeatsLbl, 25, 180);
    placeKnob(buildSlider, buildLbl, 145, 180);
    placeKnob(gateSlider, gateLbl, 265, 180);
    placeKnob(fadeInSlider, fadeInLbl, 385, 180);
    placeKnob(filterSlider, filterLbl, 505, 180);

    placeKnob(panSlider, panLbl, 85, 325);
    placeKnob(pitchSlider, pitchLbl, 215, 325);
    placeKnob(swellSlider, swellLbl, 345, 325);
    placeKnob(outputSlider, outputLbl, 475, 325);
}

#pragma once

#include <JuceHeader.h>
#include <vector>

class ReverseAndStuttersAudioProcessor : public juce::AudioProcessor
{
public:
    ReverseAndStuttersAudioProcessor();
    ~ReverseAndStuttersAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    double currentSampleRate = 44100.0;
    juce::AudioBuffer<float> reverseBuffer;
    int reverseWritePos = 0;
    int reverseReadPos = 0;
    bool reverseActive = false;

    juce::AudioBuffer<float> stutterBuffer;
    int stutterWritePos = 0;
    int stutterReadPos = 0;
    int stutterCapturedSamples = 0;
    int stutterTargetSamples = 22050;
    bool stutterCapturing = false;
    bool stutterPlaying = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseAndStuttersAudioProcessor)
};

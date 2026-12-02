#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

ReverseAndStuttersAudioProcessor::ReverseAndStuttersAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#else
     :
#endif
       apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

ReverseAndStuttersAudioProcessor::~ReverseAndStuttersAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ReverseAndStuttersAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverseMix", 1 },
        "Reverse Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverseLength", 1 },
        "Reverse Length",
        juce::NormalisableRange<float> (50.0f, 1000.0f, 1.0f),
        350.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterRate", 1 },
        "Stutter Rate",
        juce::NormalisableRange<float> (1.0f, 32.0f, 0.1f),
        8.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterMix", 1 },
        "Stutter Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "stutterGate", 1 },
        "Stutter Gate",
        false));

    return { params.begin(), params.end() };
}

const juce::String ReverseAndStuttersAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ReverseAndStuttersAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool ReverseAndStuttersAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool ReverseAndStuttersAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double ReverseAndStuttersAudioProcessor::getTailLengthSeconds() const
{
    return 1.0;
}

int ReverseAndStuttersAudioProcessor::getNumPrograms()
{
    return 1;
}

int ReverseAndStuttersAudioProcessor::getCurrentProgram()
{
    return 0;
}

void ReverseAndStuttersAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String ReverseAndStuttersAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void ReverseAndStuttersAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void ReverseAndStuttersAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    const int maxReverseSamples = static_cast<int> (currentSampleRate * 1.5) + 16;
    reverseBuffer.setSize (2, maxReverseSamples);
    reverseBuffer.clear();
    reverseWritePos = 0;
    reverseReadPos = 0;
    reverseActive = false;

    const int maxStutterSamples = static_cast<int> (currentSampleRate * 2.0) + 16;
    stutterBuffer.setSize (2, maxStutterSamples);
    stutterBuffer.clear();
    stutterWritePos = 0;
    stutterReadPos = 0;
    stutterCapturedSamples = 0;
    stutterTargetSamples = juce::jmax (64, static_cast<int> (currentSampleRate / 8.0));
    stutterCapturing = false;
    stutterPlaying = false;
}

void ReverseAndStuttersAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool ReverseAndStuttersAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void ReverseAndStuttersAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    const float reverseMix = apvts.getRawParameterValue ("reverseMix")->load();
    const float reverseLengthMs = apvts.getRawParameterValue ("reverseLength")->load();
    const float stutterRateHz = apvts.getRawParameterValue ("stutterRate")->load();
    const float stutterMix = apvts.getRawParameterValue ("stutterMix")->load();
    const bool stutterGate = apvts.getRawParameterValue ("stutterGate")->load() > 0.5f;

    const int revSize = reverseBuffer.getNumSamples();
    const int revWindow = juce::jlimit (64, revSize - 1,
        static_cast<int> ((reverseLengthMs * 0.001f) * static_cast<float> (currentSampleRate)));

    const int stutSize = stutterBuffer.getNumSamples();
    const int desiredStutterLen = juce::jlimit (64, stutSize - 1,
        static_cast<int> (currentSampleRate / juce::jmax (0.5f, stutterRateHz)));

    if (stutterMix > 0.001f && ! stutterCapturing && ! stutterPlaying)
    {
        stutterCapturing = true;
        stutterCapturedSamples = 0;
        stutterTargetSamples = desiredStutterLen;
        stutterWritePos = 0;
    }
    else if (stutterMix <= 0.001f)
    {
        stutterCapturing = false;
        stutterPlaying = false;
        stutterCapturedSamples = 0;
        stutterReadPos = 0;
    }

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float revOutL = 0.0f;
        float revOutR = 0.0f;

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const int inCh = juce::jmin (ch, juce::jmax (0, totalNumInputChannels - 1));
            const float drySample = totalNumInputChannels > 0 ? buffer.getSample (inCh, sample) : 0.0f;

            const int revCh = juce::jmin (ch, reverseBuffer.getNumChannels() - 1);
            reverseBuffer.setSample (revCh, reverseWritePos, drySample);

            int readIdx = reverseWritePos - (revWindow - reverseReadPos);
            while (readIdx < 0)
                readIdx += revSize;
            readIdx %= revSize;

            const float revSample = reverseBuffer.getSample (revCh, readIdx);
            if (ch == 0) revOutL = revSample;
            if (ch == 1) revOutR = revSample;
            if (totalNumOutputChannels == 1) revOutR = revOutL;

            float stutSample = drySample;
            const int stutCh = juce::jmin (ch, stutterBuffer.getNumChannels() - 1);

            if (stutterCapturing)
            {
                stutterBuffer.setSample (stutCh, stutterWritePos, drySample);
                if (ch == totalNumOutputChannels - 1)
                {
                    stutterWritePos = (stutterWritePos + 1) % stutSize;
                    ++stutterCapturedSamples;
                    if (stutterCapturedSamples >= stutterTargetSamples)
                    {
                        stutterCapturing = false;
                        stutterPlaying = true;
                        stutterReadPos = 0;
                        stutterTargetSamples = desiredStutterLen;
                    }
                }
            }
            else if (stutterPlaying && stutterTargetSamples > 0)
            {
                const int wrappedRead = stutterReadPos % stutterTargetSamples;
                stutSample = stutterBuffer.getSample (stutCh, wrappedRead);

                if (stutterGate)
                {
                    const float phase = static_cast<float> (wrappedRead) / static_cast<float> (stutterTargetSamples);
                    const float env = phase < 0.75f ? 1.0f : juce::jmax (0.0f, (1.0f - phase) / 0.25f);
                    stutSample *= env;
                }

                if (ch == totalNumOutputChannels - 1)
                {
                    ++stutterReadPos;
                    if (stutterReadPos >= stutterTargetSamples * 8)
                    {
                        stutterTargetSamples = desiredStutterLen;
                        stutterReadPos = 0;
                    }
                }
            }

            const float chosenReverse = (ch == 0) ? revOutL : revOutR;
            const float afterReverse = drySample * (1.0f - reverseMix) + chosenReverse * reverseMix;
            const float finalSample = afterReverse * (1.0f - stutterMix) + stutSample * stutterMix;

            buffer.setSample (ch, sample, finalSample);
        }

        reverseWritePos = (reverseWritePos + 1) % revSize;
        reverseReadPos = (reverseReadPos + 1) % revWindow;
    }
}

bool ReverseAndStuttersAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* ReverseAndStuttersAudioProcessor::createEditor()
{
    return new ReverseAndStuttersAudioProcessorEditor (*this);
}

void ReverseAndStuttersAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ReverseAndStuttersAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ReverseAndStuttersAudioProcessor();
}

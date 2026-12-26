/*
  ==============================================================================

    SynthProcessor.cpp
    Created: 25 Dec 2026 3:31:49pm
    Author:  ilyas

  ==============================================================================
*/

#include <JuceHeader.h>
#include "SynthProcessor.h"


//==============================================================================
SynthProcessor::SynthProcessor() : AudioProcessor(BusesProperties()
    .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    apvts(*this, nullptr, "Parameters", createParameterLayout())

{
    synth.clearVoices();
    for (int i = 0; i < 64; ++i)
        synth.addVoice(new SynthVoice());
    synth.clearSounds();
    synth.addSound(new SynthSound());
}

SynthProcessor::~SynthProcessor()
{
}
void SynthProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{


    synth.setCurrentPlaybackSampleRate(sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*>(synth.getVoice(i))) {
            voice->prepareToPlay(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
        }
    }
}

void SynthProcessor::releaseResources()
{
    synth.allNotesOff(0, false);
}

void SynthProcessor::processBlock(juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*>(synth.getVoice(i))) {
            voice->updateADSR(apvts);
            voice->updateOSC(apvts);
        }
    }
    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
   

}
juce::AudioProcessorValueTreeState::ParameterLayout
SynthProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;


    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "OSC", 1 }, "Oscillator",
        juce::StringArray{ "Sine", "Saw", "Square","Piano"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ATTACK", 1 }, "Attack",
        juce::NormalisableRange<float>{ 0.01f, 1.0f }, 0.1f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "DECAY", 1 }, "Decay",
        juce::NormalisableRange<float>{ 0.1f, 3.0f }, 0.1f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "SUSTAIN", 1 }, "Sustain",
        juce::NormalisableRange<float>{ 0.0f, 1.0f }, 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "RELEASE", 1 }, "Release",
        juce::NormalisableRange<float>{ 0.1f, 3.0f }, 0.4f));

    return { params.begin(), params.end() };
}



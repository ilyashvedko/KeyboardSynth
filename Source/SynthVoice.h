/*
  ==============================================================================

    SynthVoice.h
    Created: 21 Dec 2026 7:47:21pm
    Author:  ilyas

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "SynthSound.h"

//==============================================================================
/*
*/
class SynthVoice  : public juce::SynthesiserVoice
{
public:
    SynthVoice()
    {
    }
    ~SynthVoice() override
    {
    }
    bool canPlaySound (juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<SynthSound*> (sound) != nullptr;
    }
    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition) override
    {
        
        osc.setFrequency(juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber),true);;
        adsr.noteOn();
    }
    void updateADSR(juce::AudioProcessorValueTreeState& apvts) {
        auto* attack = apvts.getRawParameterValue("ATTACK");
        auto* decay = apvts.getRawParameterValue("DECAY");
        auto* sustain = apvts.getRawParameterValue("SUSTAIN");
        auto* release = apvts.getRawParameterValue("RELEASE");
        if (!attack || !decay || !sustain || !release) return;
        const juce::ADSR::Parameters p{ attack->load(), decay->load(),
                                        sustain->load(), release->load() };

        if (p.attack == adsrParams.attack && p.decay == adsrParams.decay
            && p.sustain == adsrParams.sustain && p.release == adsrParams.release)
            return;

        adsrParams = p;
        adsr.setParameters(adsrParams);
        

    }
    void updateOSC(juce::AudioProcessorValueTreeState& apvts)
    {
        auto* oscParam = apvts.getRawParameterValue("OSC");
        if (!oscParam) return;

        int index = static_cast<int>(oscParam->load());
        if (index == currentOscIndex) return;
        currentOscIndex = index;

        switch (index)
        {
        case 0: osc.initialise([](float x) { return std::sin(x); }); break;
        case 1: osc.initialise([](float x) { return x / juce::MathConstants<float>::pi; }); break;
        case 2: osc.initialise([](float x) { return x < 0.0f ? -1.0f : 1.0f; }); break;
        case 3:
            osc.initialise([](float x) {
                return (std::sin(x)
                    + 0.5f * std::sin(2.0f * x)
                    + 0.25f * std::sin(3.0f * x)) / 1.75f;
                });
            break;
        }
    }
    void prepareToPlay(double sampleRate, int samplesPerBlock, int outputchannels) {
        
        adsr.setSampleRate(sampleRate);
        
        

        juce::dsp::ProcessSpec spec;
        spec.maximumBlockSize = samplesPerBlock;
        spec.sampleRate = sampleRate;
        spec.numChannels = outputchannels;

        osc.prepare(spec);
        gain.prepare(spec);
        gain.setGainLinear(0.03f);
       

        voiceBuffer.setSize(outputchannels, samplesPerBlock);

        isPrepared = true;
    }
    void renderNextBlock(juce::AudioSampleBuffer& outputBuffer, int startSample, int numSamples) override
    {
        if (!isPrepared || !adsr.isActive())
            return;
        voiceBuffer.setSize(outputBuffer.getNumChannels(), numSamples, false, false, true);
        voiceBuffer.clear();
        juce::dsp::AudioBlock<float> block(voiceBuffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        osc.process(context);
        adsr.applyEnvelopeToBuffer(voiceBuffer, 0, numSamples);
        gain.process(context);
        for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
            outputBuffer.addFrom(ch, startSample, voiceBuffer, ch, 0, numSamples);
        if (!adsr.isActive())
            clearCurrentNote();

        
    }
    void stopNote(float velocity, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }
    void 	controllerMoved(int controllerNumber, int newControllerValue) override {};

    void 	pitchWheelMoved(int newPitchWheelValue) override 
    {

    }

private:
    juce::ADSR adsr;
    juce::ADSR::Parameters adsrParams;
    juce::dsp::Oscillator<float> osc{ [](float x) {return sin(x);} };
    juce::dsp::Gain<float> gain;
    juce::dsp::ProcessSpec lastSpec{};
    juce::AudioBuffer<float> voiceBuffer;
    int currentOscIndex = 0;
    bool isPrepared{ false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthVoice)
};

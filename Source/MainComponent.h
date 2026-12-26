#pragma once

#include <JuceHeader.h>
#include "SynthVoice.h"
#include "SynthSound.h"
#include "SynthProcessor.h"
#include "MidiRecorder.h"


//==============================================================================

class MainComponent : public juce::AudioAppComponent,
    public juce::Timer
{
public:
    //==============================================================================
    MainComponent();
    ~MainComponent() override;

    //==============================================================================
    void timerCallback() override;
    void setMidiInput(int index);
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;
    //==============================================================================
    void paint(juce::Graphics& g) override;
    void resized() override;
    //==============================================================================
    bool keyStateChanged(bool isKeyDown) override;
    void focusOfChildComponentChanged(FocusChangeType cause) override;

private:
    //==============================================================================
    static constexpr int numPcKeys = 36;    
    bool pcKeyDown[numPcKeys]{};           
    int  pcKeyNote[numPcKeys]{};          

    void releaseAllPcKeys();
    void startRecording();
    void stopAll();
    void saveRecording();
    void openRecording();
    void releaseAllNotes();
    void updateButtons();

    MidiRecorder recorder;
    std::atomic<bool> notesOffRequested{ false };

    juce::MidiMessageCollector midiCollector;
    SynthProcessor synthProcessor;
    juce::ComboBox midiInputList;
    juce::Label midiInputListLabel;
    juce::MidiKeyboardState keyboardState;
    juce::MidiKeyboardComponent keyboardComponent;
    juce::ComboBox sampleList;
    juce::Label sampleListLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> oscAttachment;

    juce::Slider AttackSlider;
    juce::Label AttackSliderLabel;
    juce::Slider DecaySlider;
    juce::Label DecaySliderLabel;
    juce::Slider SustainSlider;
    juce::Label SustainSliderLabel;
    juce::Slider RealeaseSlider;
    juce::Label RealeaseSliderLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sustainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> realeaseAttachment;
    juce::TextButton recordButton;
    juce::TextButton stopButton;
    juce::TextButton openButton;

    std::unique_ptr<juce::FileChooser> fileChooser;
    bool dialogOpen = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

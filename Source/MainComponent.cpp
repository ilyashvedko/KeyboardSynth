#include "MainComponent.h"

namespace
{
    char pcKeys[] = "1234567890qwertyuiopasdfghjklzxcvbnm";

    int noteForKey(int index, juce::ModifierKeys mods)
    {
        if (mods.isAltDown() || mods.isCtrlDown())
            return 0;

        static int whiteSteps[] = { 0, 2, 4, 5, 7, 9, 11 };
        const int step = whiteSteps[index % 7];
        int note = 36 + 12 * (index / 7) + step;

        if (mods.isShiftDown() && step != 4 && step != 11 && note < 96)
            ++note;

        return note;
    }
}

//==============================================================================
MainComponent::MainComponent() : keyboardComponent(keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    //===========================================================================GUI
    addAndMakeVisible(midiInputList);
    midiInputList.setTextWhenNoChoicesAvailable("No MIDI Inputs Enabled");
    auto midiInputs = juce::MidiInput::getAvailableDevices();
    juce::StringArray midiInputNames;
    for (juce::MidiDeviceInfo input : midiInputs)
        midiInputNames.add(input.name);
    midiInputList.addItemList(midiInputNames, 1);
    midiInputList.onChange = [this] { setMidiInput(midiInputList.getSelectedItemIndex()); };
    for (juce::MidiDeviceInfo input : midiInputs)
    {
        if (deviceManager.isMidiInputDeviceEnabled(input.identifier))
        {
            setMidiInput(midiInputs.indexOf(input));
            break;
        }
    }
    if (midiInputList.getSelectedId() == 0)
        setMidiInput(0);
    addAndMakeVisible(midiInputListLabel);
    midiInputListLabel.setText("MIDI Input:", juce::dontSendNotification);
    midiInputListLabel.setColour(juce::Label::textColourId, juce::Colours::black);
    midiInputListLabel.attachToComponent(&midiInputList, true);

    addAndMakeVisible(sampleList);
    sampleList.addItemList({ "Sine", "Saw", "Square","Piano" }, 1);
    oscAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        synthProcessor.apvts, "OSC", sampleList);


    addAndMakeVisible(sampleListLabel);
    sampleListLabel.setText("Sample list:", juce::dontSendNotification);
    sampleListLabel.setColour(juce::Label::textColourId, juce::Colours::black);
    sampleListLabel.attachToComponent(&sampleList, false);

    addAndMakeVisible(recordButton);
    recordButton.setButtonText("Record");


    addAndMakeVisible(stopButton);
    stopButton.setButtonText("Stop");


    addAndMakeVisible(openButton);
    openButton.setButtonText("Open");

    recordButton.onClick = [this] { startRecording(); };
    stopButton.onClick = [this] { stopAll(); };
    openButton.onClick = [this] { openRecording(); };

    for (auto* button : { &recordButton, &stopButton, &openButton })
    {
        button->setWantsKeyboardFocus(false);
        button->setMouseClickGrabsKeyboardFocus(false);
    }
    updateButtons();


    //===========================================================================MAPPING
    addAndMakeVisible(keyboardComponent);
    keyboardComponent.clearKeyMappings(); 

    //===========================================================================SLIDER
    addAndMakeVisible(AttackSlider);
    AttackSlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
    AttackSlider.setRange(0.01f, 1.0f);
    AttackSlider.setValue(0.1f);
    AttackSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        synthProcessor.apvts, "ATTACK", AttackSlider);

    addAndMakeVisible(AttackSliderLabel);
    AttackSliderLabel.setText("Attack:", juce::dontSendNotification);
    AttackSliderLabel.setColour(juce::Label::textColourId, juce::Colours::black);
    AttackSliderLabel.attachToComponent(&AttackSlider, false);

    addAndMakeVisible(DecaySlider);
    DecaySlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
    DecaySlider.setRange(0.1f, 3.0f);
    DecaySlider.setValue(1.0f);
    DecaySlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    decayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        synthProcessor.apvts, "DECAY", DecaySlider);

    addAndMakeVisible(DecaySliderLabel);
    DecaySliderLabel.setText("Decay:", juce::dontSendNotification);
    DecaySliderLabel.setColour(juce::Label::textColourId, juce::Colours::black);
    DecaySliderLabel.attachToComponent(&DecaySlider, false);

    addAndMakeVisible(SustainSlider);
    SustainSlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
    SustainSlider.setRange(0.0f, 1.0f);
    SustainSlider.setValue(0.0f);
    SustainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    sustainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        synthProcessor.apvts, "SUSTAIN", SustainSlider);

    addAndMakeVisible(SustainSliderLabel);
    SustainSliderLabel.setText("Sustain:", juce::dontSendNotification);
    SustainSliderLabel.setColour(juce::Label::textColourId, juce::Colours::black);
    SustainSliderLabel.attachToComponent(&SustainSlider, false);

    addAndMakeVisible(RealeaseSlider);
    RealeaseSlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
    RealeaseSlider.setRange(0.1f, 3.0f);
    RealeaseSlider.setValue(0.1f);
    RealeaseSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    realeaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        synthProcessor.apvts, "RELEASE", RealeaseSlider);

    addAndMakeVisible(RealeaseSliderLabel);
    RealeaseSliderLabel.setText("Realease:", juce::dontSendNotification);
    RealeaseSliderLabel.setColour(juce::Label::textColourId, juce::Colours::black);
    RealeaseSliderLabel.attachToComponent(&RealeaseSlider, false);


    sampleList.onChange = [this]
        {
            int idx = sampleList.getSelectedItemIndex();
            switch (idx)
            {
            case 0:
                AttackSlider.setValue(0.10f);
                DecaySlider.setValue(0.30f);
                SustainSlider.setValue(0.80f);
                RealeaseSlider.setValue(0.40f);
                break;
            case 1:
                AttackSlider.setValue(0.05f);
                DecaySlider.setValue(0.20f);
                SustainSlider.setValue(0.60f);
                RealeaseSlider.setValue(0.25f);
                break;
            case 2:
                AttackSlider.setValue(0.02f);
                DecaySlider.setValue(0.10f);
                SustainSlider.setValue(0.50f);
                RealeaseSlider.setValue(0.15f);
                break;
            case 3:
                AttackSlider.setValue(0.01f);
                DecaySlider.setValue(2.0f);
                SustainSlider.setValue(0.0f);
                RealeaseSlider.setValue(0.3f);
                break;
            }
        };
    sampleList.onChange();
    //===========================================================================WINDOW
    setSize(1220, 450);
    startTimer(400);


    if (juce::RuntimePermissions::isRequired(juce::RuntimePermissions::recordAudio)
        && !juce::RuntimePermissions::isGranted(juce::RuntimePermissions::recordAudio))
    {
        juce::RuntimePermissions::request(juce::RuntimePermissions::recordAudio,
            [&](bool granted) { setAudioChannels(granted ? 2 : 0, 2); });
    }
    else
    {

        setAudioChannels(2, 2);
    }
}

MainComponent::~MainComponent()
{
    stopTimer();
    for (auto& input : juce::MidiInput::getAvailableDevices())
        deviceManager.removeMidiInputDeviceCallback(input.identifier, &midiCollector);
    shutdownAudio();
}

//==============================================================================


void MainComponent::timerCallback()
{
    if (isShowing() && !keyboardComponent.hasKeyboardFocus(true))
        keyboardComponent.grabKeyboardFocus();
}

bool MainComponent::keyStateChanged(bool)
{
    const auto mods = juce::ModifierKeys::getCurrentModifiers();
    bool used = false;

    for (int i = 0; i < numPcKeys; ++i)
    {
        const bool down = juce::KeyPress::isKeyCurrentlyDown(pcKeys[i]);
        if (down == pcKeyDown[i])
            continue;                    

        pcKeyDown[i] = down;
        used = true;

        if (down)
        {
            pcKeyNote[i] = noteForKey(i, mods);
            if (pcKeyNote[i] > 0)
                keyboardState.noteOn(1, pcKeyNote[i], 1.0f);
        }
        else if (pcKeyNote[i] > 0)
        {
            keyboardState.noteOff(1, pcKeyNote[i], 0.0f);
            pcKeyNote[i] = 0;
        }
    }

    return used;
}

void MainComponent::focusOfChildComponentChanged(FocusChangeType)
{
    if (!hasKeyboardFocus(true))
        releaseAllPcKeys();
}

void MainComponent::releaseAllPcKeys()
{
    for (int i = 0; i < numPcKeys; ++i)
    {
        if (pcKeyNote[i] > 0)
            keyboardState.noteOff(1, pcKeyNote[i], 0.0f);

        pcKeyDown[i] = false;
        pcKeyNote[i] = 0;
    }
}
void MainComponent::setMidiInput(int index)
{
    auto list = juce::MidiInput::getAvailableDevices();
    if (index < 0 || index >= list.size()) return;
    for (auto& input : list)
        deviceManager.removeMidiInputDeviceCallback(input.identifier, &midiCollector);

    auto newInput = list[index];
    deviceManager.setMidiInputDeviceEnabled(newInput.identifier, true);
    deviceManager.addMidiInputDeviceCallback(newInput.identifier, &midiCollector);

    midiInputList.setSelectedId(index + 1, juce::dontSendNotification);
}
void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    synthProcessor.prepareToPlay(sampleRate, samplesPerBlockExpected);
    midiCollector.reset(sampleRate);
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    bufferToFill.clearActiveBufferRegion();
    juce::MidiBuffer incomingMidi;
    midiCollector.removeNextBlockOfMessages(incomingMidi, bufferToFill.numSamples);
    if (notesOffRequested.exchange(false))
        synthProcessor.getSynth().allNotesOff(0, true);
    keyboardState.processNextMidiBuffer(incomingMidi, 0, bufferToFill.numSamples, true);

    const bool wasPlaying = recorder.getState() == MidiRecorder::State::playing;
    recorder.process(incomingMidi, bufferToFill.numSamples);

    if (wasPlaying)
        keyboardState.processNextMidiBuffer(incomingMidi, 0, bufferToFill.numSamples, false);
    juce::AudioBuffer<float> tempBuffer(bufferToFill.buffer->getArrayOfWritePointers(),
        bufferToFill.buffer->getNumChannels(),
        bufferToFill.startSample,
        bufferToFill.numSamples);
    synthProcessor.processBlock(tempBuffer, incomingMidi);
}

void MainComponent::releaseResources()
{

}

//==============================================================================
void MainComponent::paint(juce::Graphics& g)
{
    g.fillCheckerBoard(getLocalBounds().toFloat(), 40.0f, 40.0f, juce::Colours::moccasin, juce::Colours::blanchedalmond);
}

void MainComponent::resized()
{
    midiInputList.setBounds(140, 10, getWidth() - 280, 20);
    sampleList.setBounds(520, 60, 150, 20);
    keyboardComponent.setBounds(10, getHeight() - 200, getWidth() - 20, 190);
    AttackSlider.setBounds(120, keyboardComponent.getHeight() - 130, 80, 150);
    DecaySlider.setBounds(220, keyboardComponent.getHeight() - 130, 80, 150);
    SustainSlider.setBounds(320, keyboardComponent.getHeight() - 130, 80, 150);
    RealeaseSlider.setBounds(420, keyboardComponent.getHeight() - 130, 80, 150);

    const int btnW = 100, btnH = 28, gap = 8;
    const int x = getWidth() - btnW - 10;
    recordButton.setBounds(x, 10, btnW, btnH);
    stopButton.setBounds(x, 10 + btnH + gap, btnW, btnH);
    openButton.setBounds(x, 10 + 2 * (btnH + gap), btnW, btnH);

}
void MainComponent::startRecording()
{
    recorder.stop();
    releaseAllNotes();
    recorder.startRecording();
    updateButtons();
}

void MainComponent::stopAll()
{
    const bool hasRecording = recorder.stop();
    releaseAllNotes();
    updateButtons();

    if (hasRecording)
        saveRecording();
}

void MainComponent::releaseAllNotes()
{
    releaseAllPcKeys();
    keyboardState.allNotesOff(0);
    notesOffRequested = true;
}

void MainComponent::saveRecording()
{
    releaseAllPcKeys();
    dialogOpen = true;
    updateButtons();

    fileChooser = std::make_unique<juce::FileChooser>("Save record",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("record.mid"),
        "*.mid");

    const auto flags = juce::FileBrowserComponent::saveMode
        | juce::FileBrowserComponent::canSelectFiles
        | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser)
        {
            dialogOpen = false;
            updateButtons();

            const auto file = chooser.getResult();
            if (file == juce::File())
                return;

            if (!recorder.saveTo(file.withFileExtension("mid")))
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "Error", "Не удалось сохранить MIDI файл");
        });
}

void MainComponent::openRecording()
{
    recorder.stop();
    releaseAllNotes();
    dialogOpen = true;
    updateButtons();

    fileChooser = std::make_unique<juce::FileChooser>("Open MIDI file",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.mid;*.midi");

    const auto flags = juce::FileBrowserComponent::openMode
        | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser)
        {
            dialogOpen = false;

            const auto file = chooser.getResult();
            if (file != juce::File() && !recorder.loadAndPlay(file))
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "Error", "Не удалось открыть MIDI файл");

            updateButtons();
        });
}

void MainComponent::updateButtons()
{
    const auto state = recorder.getState();
    const bool recording = state == MidiRecorder::State::recording;

    recordButton.setColour(juce::TextButton::buttonColourId,
        recording ? juce::Colours::red
        : getLookAndFeel().findColour(juce::TextButton::buttonColourId));
    recordButton.setEnabled(!recording && !dialogOpen);
    stopButton.setEnabled(state != MidiRecorder::State::idle);
    openButton.setEnabled(!recording && !dialogOpen);
}
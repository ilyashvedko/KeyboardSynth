#pragma once

#include <JuceHeader.h>
#include <vector>

class MidiRecorder
{
public:
    enum class State { idle, recording, playing };

    MidiRecorder() { events.reserve(maxEvents); }

    State getState() const
    {
        const juce::ScopedLock sl(lock);
        return state;
    }

    void setSampleRate(double newRate)
    {
        const juce::ScopedLock sl(lock);
        sampleRate = newRate;
    }

    void startRecording()
    {
        const juce::ScopedLock sl(lock);
        events.clear();
        position = 0.0;
        state = State::recording;
    }
    bool stop()
    {
        const juce::ScopedLock sl(lock);
        const bool hasRecording = state == State::recording && !events.empty();

        if (hasRecording)
            closeHangingNotes();

        state = State::idle;
        return hasRecording;
    }

    void process(juce::MidiBuffer& midi, int numSamples)
    {
        const juce::ScopedLock sl(lock);
        const double blockLength = numSamples / sampleRate;

        if (state == State::recording)
        {
            for (const auto metadata : midi)
            {
                auto message = metadata.getMessage();

                if (message.isSysEx() || message.isMetaEvent())
                    continue;

                if (events.empty())
                {
                    if (!message.isNoteOn())
                        continue;

                    position = -metadata.samplePosition / sampleRate;
                }

                message.setTimeStamp(position + metadata.samplePosition / sampleRate);

                if (events.size() < maxEvents)
                    events.push_back(message);
            }

            if (!events.empty())
                position += blockLength;
        }
        else if (state == State::playing)
        {
            const double blockEnd = position + blockLength;

            while (nextEvent < events.size() && events[nextEvent].getTimeStamp() < blockEnd)
            {
                const auto& message = events[nextEvent++];
                const int offset = juce::roundToInt((message.getTimeStamp() - position) * sampleRate);
                midi.addEvent(message, juce::jlimit(0, numSamples - 1, offset));
            }

            position = blockEnd;

            if (nextEvent >= events.size())
                state = State::idle;
        }
    }

    bool saveTo(const juce::File& file) const
    {
        juce::MidiMessageSequence track;
        track.addEvent(juce::MidiMessage::tempoMetaEvent(microsecondsPerQuarter));

        {
            const juce::ScopedLock sl(lock);

            for (auto message : events)
            {
                message.setTimeStamp(message.getTimeStamp() * ticksPerSecond);
                track.addEvent(message);
            }
        }

        juce::MidiFile midiFile;
        midiFile.setTicksPerQuarterNote(ticksPerQuarter);
        midiFile.addTrack(track);

        juce::MemoryOutputStream stream;
        return midiFile.writeTo(stream)
            && file.replaceWithData(stream.getData(), stream.getDataSize());
    }

    bool loadAndPlay(const juce::File& file)
    {
        juce::FileInputStream stream(file);
        juce::MidiFile midiFile;

        if (!stream.openedOk() || !midiFile.readFrom(stream))
            return false;

        midiFile.convertTimestampTicksToSeconds();

        juce::MidiMessageSequence merged;
        for (int i = 0; i < midiFile.getNumTracks(); ++i)
            merged.addSequence(*midiFile.getTrack(i), 0.0);

        std::vector<juce::MidiMessage> loaded;
        loaded.reserve(juce::jmax(maxEvents, (size_t)merged.getNumEvents()));

        for (const auto* holder : merged)
            if (!holder->message.isMetaEvent() && !holder->message.isSysEx())
                loaded.push_back(holder->message);

        if (loaded.empty())
            return false;

        const juce::ScopedLock sl(lock);
        events.swap(loaded);
        nextEvent = 0;
        position = 0.0;
        state = State::playing;
        return true;
    }

private:
    void closeHangingNotes()
    {
        bool held[16][128] = {};

        for (const auto& message : events)
            if (message.isNoteOnOrOff())
                held[message.getChannel() - 1][message.getNoteNumber()] = message.isNoteOn();

        for (int channel = 0; channel < 16; ++channel)
            for (int note = 0; note < 128; ++note)
                if (held[channel][note])
                {
                    auto off = juce::MidiMessage::noteOff(channel + 1, note);
                    off.setTimeStamp(position);
                    events.push_back(off);
                }
    }

    static constexpr size_t maxEvents = 100000;
    static constexpr int ticksPerQuarter = 960;
    static constexpr int microsecondsPerQuarter = 500000;
    static constexpr double ticksPerSecond = ticksPerQuarter * 1000000.0 / microsecondsPerQuarter;

    juce::CriticalSection lock;
    std::vector<juce::MidiMessage> events;
    State state = State::idle;
    double sampleRate = 44100.0;
    double position = 0.0;
    size_t nextEvent = 0;
};
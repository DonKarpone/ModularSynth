/*
  ==============================================================================

    Arpeggiator.cpp
    Created: 5 Feb 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "Arpeggiator.h"
#include <algorithm>
#include <cmath>

//==============================================================================
Arpeggiator::Arpeggiator()
{
}

void Arpeggiator::prepare (double sr)
{
    sampleRate = sr > 0.0 ? sr : 44100.0;
    sampleCounter = 0.0;
    gateOpen = false;
    lastPlayedIndex = -1;
    updateArpNotes();
}

void Arpeggiator::setMode (Mode newMode)
{
    if (currentMode != newMode)
    {
        currentMode = newMode;
        currentStep = 0;  // Reset step only when mode actually changes
    }
}

void Arpeggiator::setTempo (float bpm)
{
    tempoBpm = juce::jlimit (20.0f, 400.0f, bpm);
}

void Arpeggiator::setGate (float gatePercentage_)
{
    gatePercentage = juce::jlimit (0.1f, 1.0f, gatePercentage_);
}

void Arpeggiator::setOctaveRange (int range)
{
    octaveRange = juce::jlimit (1, 4, range);
}

void Arpeggiator::setNotePattern (const std::vector<int>& pattern)
{
    customPattern = pattern;
}

void Arpeggiator::setHostSync (bool useHostBpm)
{
    hostSync = useHostBpm;
}

void Arpeggiator::setHostTempo (float bpm)
{
    hostTempoBpm = juce::jlimit (20.0f, 400.0f, bpm);
}

void Arpeggiator::noteOn (int noteNumber, float velocity)
{
    noteNumber = juce::jlimit (0, 127, noteNumber);
    auto it = std::find_if (activeNotes.begin(), activeNotes.end(),
        [noteNumber] (const HeldNote& n) { return n.noteNumber == noteNumber; });
    if (it == activeNotes.end())
    {
        activeNotes.push_back ({ noteNumber, velocity });
        std::sort (activeNotes.begin(), activeNotes.end(),
            [] (const HeldNote& a, const HeldNote& b) { return a.noteNumber < b.noteNumber; });
        updateArpNotes();
        currentStep = 0;
    }
}

void Arpeggiator::noteOff (int noteNumber)
{
    activeNotes.erase (
        std::remove_if (activeNotes.begin(), activeNotes.end(),
            [noteNumber] (const HeldNote& n) { return n.noteNumber == noteNumber; }),
        activeNotes.end());
    updateArpNotes();
    if (arpNotes.empty())
    {
        gateOpen = false;
        lastPlayedIndex = -1;
    }
}

void Arpeggiator::allNotesOff()
{
    activeNotes.clear();
    arpNotes.clear();
    gateOpen = false;
    lastPlayedIndex = -1;
    currentStep = 0;
}

void Arpeggiator::updateArpNotes()
{
    arpNotes.clear();
    if (activeNotes.empty())
        return;

    // Build base notes (lowest note from each chord)
    std::vector<int> baseNotes;
    for (const auto& n : activeNotes)
        baseNotes.push_back (n.noteNumber);

    // Expand by octave range
    for (int oct = 0; oct < octaveRange; ++oct)
    {
        for (int n : baseNotes)
        {
            int shifted = n + oct * 12;
            if (shifted <= 127)
                arpNotes.push_back (shifted);
        }
    }

    if (arpNotes.empty())
        return;

    // Sort for Up/Down modes
    std::sort (arpNotes.begin(), arpNotes.end());

    switch (currentMode)
    {
        case Mode::Up:
            // Already ascending
            break;
        case Mode::Down:
            std::reverse (arpNotes.begin(), arpNotes.end());
            break;
        case Mode::UpDown:
        {
            std::vector<int> upDown;
            for (size_t i = 0; i < arpNotes.size(); ++i)
                upDown.push_back (arpNotes[i]);
            for (int i = static_cast<int> (arpNotes.size()) - 2; i >= 1; --i)
                upDown.push_back (arpNotes[static_cast<size_t> (i)]);
            arpNotes = std::move (upDown);
            break;
        }
        case Mode::Random:
        {
            std::shuffle (arpNotes.begin(), arpNotes.end(), rng);
            break;
        }
        case Mode::Custom:
            if (! customPattern.empty())
            {
                arpNotes.clear();
                int minNote = baseNotes.front();
                for (int offset : customPattern)
                {
                    int note = minNote + offset;
                    if (note >= 0 && note <= 127)
                        arpNotes.push_back (note);
                }
            }
            break;
        default:
            break;
    }
}

int Arpeggiator::getNextNote()
{
    if (arpNotes.empty())
        return -1;
    int idx = currentStep % static_cast<int> (arpNotes.size());
    if (idx < 0)
        idx += static_cast<int> (arpNotes.size());
    return arpNotes[static_cast<size_t> (idx)];
}

void Arpeggiator::process (juce::MidiBuffer& outputMidi, int numSamples)
{
    if (currentMode == Mode::Off)
        return;

    // User released all keys — immediately stop the currently playing note
    if (arpNotes.empty())
    {
        if (currentPlayingNote >= 0)
        {
            outputMidi.addEvent (juce::MidiMessage::noteOff (midiChannel, currentPlayingNote), 0);
            currentPlayingNote = -1;
            gateOpen = false;
        }
        return;
    }

    float effectiveBpm = hostSync ? hostTempoBpm : tempoBpm;
    if (effectiveBpm < 1.0f)
        effectiveBpm = 120.0f;

    // Steps per beat: 1/16 note = 4 steps per beat
    const double stepsPerBeat = 4.0;
    double beatsPerSecond = effectiveBpm / 60.0;
    double stepsPerSecond = beatsPerSecond * stepsPerBeat;
    stepSize = sampleRate / stepsPerSecond;
    gateTimeSamples = stepSize * static_cast<double> (gatePercentage);

    if (stepSize < 1.0)
        stepSize = 1.0;

    float currentVelocity = 0.8f;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        sampleCounter += 1.0;

        // Gate expired: note off
        if (gateOpen && currentPlayingNote >= 0 && sampleCounter >= gateTimeSamples)
        {
            outputMidi.addEvent (juce::MidiMessage::noteOff (midiChannel, currentPlayingNote), sample);
            gateOpen = false;
            currentPlayingNote = -1;
        }

        // Step boundary: new note
        if (sampleCounter >= stepSize)
        {
            sampleCounter = 0.0;

            if (! arpNotes.empty())
            {
                // Stop previous note before starting next (important for mono/single-voice playback)
                if (currentPlayingNote >= 0)
                {
                    outputMidi.addEvent (juce::MidiMessage::noteOff (midiChannel, currentPlayingNote), sample);
                    currentPlayingNote = -1;
                    gateOpen = false;
                }

                int note = getNextNote();
                currentStep = (currentStep + 1) % static_cast<int> (arpNotes.size());
                if (currentStep < 0)
                    currentStep += static_cast<int> (arpNotes.size());
                if (note >= 0)
                {
                    size_t velIdx = 0;
                    for (size_t i = 0; i < activeNotes.size(); ++i)
                    {
                        if (activeNotes[i].noteNumber <= note)
                            velIdx = i;
                    }
                    currentVelocity = activeNotes[velIdx].velocity;

                    outputMidi.addEvent (juce::MidiMessage::noteOn (midiChannel, note, currentVelocity), sample);
                    lastPlayedIndex = currentStep;
                    currentPlayingNote = note;
                    gateOpen = true;
                }
            }
        }
    }
}

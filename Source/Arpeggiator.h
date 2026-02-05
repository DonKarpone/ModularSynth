/*
  ==============================================================================

    Arpeggiator.h
    Created: 5 Feb 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <vector>
#include <random>

//==============================================================================
/**
    Arpeggiator for ModularSynth.
    Takes held notes and outputs them in a pattern (Up, Down, UpDown, Random, Custom).
*/
class Arpeggiator
{
public:
    enum class Mode
    {
        Off = 0,
        Up,
        Down,
        UpDown,
        Random,
        Custom
    };

    Arpeggiator();
    ~Arpeggiator() = default;

    /** Prepare for playback (call from prepareToPlay). */
    void prepare (double sampleRate);

    /**
     * Process and generate arpeggiated MIDI.
     * Call after feeding note on/off via noteOn/noteOff.
     * Output is added to outputMidi (does not replace existing events).
     */
    void process (juce::MidiBuffer& outputMidi, int numSamples);

    void setMode (Mode newMode);
    void setTempo (float bpm);
    void setGate (float gatePercentage);  // 0.1 .. 1.0
    void setOctaveRange (int range);      // 1..4
    void setNotePattern (const std::vector<int>& pattern);
    void setHostSync (bool useHostBpm);
    void setHostTempo (float bpm);        // From playhead when sync enabled

    void noteOn (int noteNumber, float velocity);
    void noteOff (int noteNumber);
    void allNotesOff();

    Mode getMode() const { return currentMode; }
    bool hasActiveNotes() const { return !activeNotes.empty(); }

private:
    void updateArpNotes();
    int getNextNote();

    struct HeldNote
    {
        int noteNumber;
        float velocity;
    };

    std::vector<HeldNote> activeNotes;
    std::vector<int> arpNotes;
    std::vector<int> customPattern;

    int currentStep = 0;
    int lastPlayedIndex = -1;
    int currentPlayingNote = -1;  // Note being held (for gate-off)
    double stepSize = 0.0;
    double sampleCounter = 0.0;
    double gateTimeSamples = 0.0;
    double gateEndSample = -1.0;
    bool gateOpen = false;

    Mode currentMode = Mode::Off;
    float tempoBpm = 120.0f;
    float gatePercentage = 0.8f;
    int octaveRange = 1;
    bool hostSync = false;
    float hostTempoBpm = 120.0f;

    double sampleRate = 44100.0;

    std::mt19937 rng { 12345 };

    static constexpr int midiChannel = 1;
};

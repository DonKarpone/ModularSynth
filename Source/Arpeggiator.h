/*
  ==============================================================================

    Arpeggiator.h
    Created: 24 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <vector>
#include <algorithm>

//==============================================================================
/**
    Arpeggiator with chord recognition and harmony patterns.
    
    Supports various arpeggio patterns and chord-based note selection.
*/
class Arpeggiator
{
public:
    //==============================================================================
    enum Pattern
    {
        Up = 0,           // Ascending
        Down,             // Descending
        UpDown,           // Up then down
        DownUp,           // Down then up
        Random,           // Random order
        Chord,            // Play chord simultaneously
        PatternCount
    };
    
    enum ChordType
    {
        Major = 0,
        Minor,
        Diminished,
        Augmented,
        Sus2,
        Sus4,
        Major7,
        Minor7,
        Dominant7,
        ChordTypeCount
    };
    
    //==============================================================================
    Arpeggiator();
    ~Arpeggiator() = default;
    
    //==============================================================================
    void prepare (double sampleRate);
    void reset();
    
    //==============================================================================
    /** Set arpeggiator enabled state. */
    void setEnabled (bool enabled) { isEnabled = enabled; }
    bool getEnabled() const { return isEnabled; }
    
    /** Set arpeggio pattern. */
    void setPattern (Pattern pattern);
    Pattern getPattern() const { return currentPattern; }
    
    /** Set tempo in BPM. */
    void setTempo (double bpm);
    
    /** Set gate time (0.0 to 1.0). */
    void setGateTime (float gateTime);
    
    /** Set octave range (1-4 octaves). */
    void setOctaveRange (int octaves);
    
    /** Set chord type for chord mode. */
    void setChordType (ChordType chordType);
    
    /** Set key/scale root note (0-11, where 0=C). */
    void setKeyRoot (int rootNote);
    
    /** Set scale mode (0=Major, 1=Minor, 2=Pentatonic, etc.). */
    void setScaleMode (int mode);
    
    //==============================================================================
    /** Process held notes and return next note to play. Returns -1 if no note. */
    int getNextNote (const std::vector<int>& heldNotes);
    
    /** Check if it's time to trigger next note. */
    bool shouldTriggerNextNote();
    
    /** Get all notes for chord mode (allocates). */
    std::vector<int> getChordNotes (int rootNote) const;

    /** Fill out with chord notes; no allocation in audio thread. */
    void getChordNotes (int rootNote, std::vector<int>& out) const;

private:
    //==============================================================================
    void updateStepTime();
    std::vector<int> buildArpeggioSequence (const std::vector<int>& notes);
    std::vector<int> getChordNotesForType (int rootNote, ChordType type) const;
    void getChordNotesForType (int rootNote, ChordType type, std::vector<int>& out) const;
    bool isNoteInScale (int note, int root, int mode) const;
    
    bool isEnabled = false;
    Pattern currentPattern = Up;
    ChordType currentChordType = Major;
    
    double sampleRate = 44100.0;
    double tempoBPM = 120.0;
    double stepTimeSamples = 0.0;
    double currentSampleCount = 0.0;
    
    float gateTime = 0.5f;  // 0.0 to 1.0
    int octaveRange = 1;
    int keyRoot = 0;  // C
    int scaleMode = 0;  // Major
    
    int currentStep = 0;
    std::vector<int> currentSequence;
    bool directionUp = true;  // For UpDown/DownUp patterns
};

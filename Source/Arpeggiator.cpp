/*
  ==============================================================================

    Arpeggiator.cpp
    Created: 24 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "Arpeggiator.h"
#include <cmath>
#include <random>
#include <algorithm>

//==============================================================================
Arpeggiator::Arpeggiator()
{
}

void Arpeggiator::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    updateStepTime();
}

void Arpeggiator::reset()
{
    currentSampleCount = 0.0;
    currentStep = 0;
    currentSequence.clear();
    directionUp = true;
}

void Arpeggiator::setPattern (Pattern pattern)
{
    currentPattern = pattern;
    currentStep = 0;
    currentSequence.clear();
}

void Arpeggiator::setTempo (double bpm)
{
    tempoBPM = juce::jlimit (20.0, 300.0, bpm);
    updateStepTime();
}

void Arpeggiator::setGateTime (float gate)
{
    gateTime = juce::jlimit (0.0f, 1.0f, gate);
}

void Arpeggiator::setOctaveRange (int octaves)
{
    octaveRange = juce::jlimit (1, 4, octaves);
}

void Arpeggiator::setChordType (ChordType type)
{
    currentChordType = type;
}

void Arpeggiator::setKeyRoot (int root)
{
    keyRoot = juce::jlimit (0, 11, root);
}

void Arpeggiator::setScaleMode (int mode)
{
    scaleMode = juce::jlimit (0, 7, mode);
}

void Arpeggiator::updateStepTime()
{
    // Calculate step time based on tempo (16th notes)
    double beatsPerSecond = tempoBPM / 60.0;
    double stepsPerBeat = 4.0;  // 16th notes
    double stepTimeSeconds = 1.0 / (beatsPerSecond * stepsPerBeat);
    stepTimeSamples = stepTimeSeconds * sampleRate;
}

bool Arpeggiator::shouldTriggerNextNote()
{
    if (! isEnabled || stepTimeSamples <= 0.0)
        return false;
    
    // Advance by block size (will be called once per block)
    currentSampleCount += 1.0;  // This will be called once per sample in a loop, or we can advance by block size
    
    if (currentSampleCount >= stepTimeSamples)
    {
        currentSampleCount = std::fmod (currentSampleCount, stepTimeSamples);  // Keep remainder for accuracy
        return true;
    }
    
    return false;
}

int Arpeggiator::getNextNote (const std::vector<int>& heldNotes)
{
    if (! isEnabled || heldNotes.empty())
        return -1;
    
    if (currentPattern == Chord)
    {
        // Chord mode: return first note (chord will be built from it)
        return heldNotes[0];
    }
    
    // Build or update sequence
    if (currentSequence.empty() || currentSequence.size() != heldNotes.size())
    {
        currentSequence = buildArpeggioSequence (heldNotes);
        currentStep = 0;
    }
    
    if (currentSequence.empty())
        return -1;
    
    // Get current note based on pattern
    int note = currentSequence[currentStep];
    
    // Advance step
    switch (currentPattern)
    {
        case Up:
            currentStep = static_cast<int> ((currentStep + 1) % currentSequence.size());
            break;
            
        case Down:
            {
                const int seqLen = static_cast<int> (currentSequence.size());
                currentStep = seqLen > 0 ? (currentStep - 1 + seqLen) % seqLen : 0;
            }
            break;
            
        case UpDown:
            if (directionUp)
            {
                currentStep++;
                const int seqLen = static_cast<int> (currentSequence.size());
                if (currentStep >= seqLen)
                {
                    currentStep = juce::jmax (0, seqLen - 2);
                    directionUp = false;
                }
            }
            else
            {
                currentStep--;
                if (currentStep < 0)
                {
                    currentStep = 1;
                    directionUp = true;
                }
            }
            break;
            
        case DownUp:
            if (! directionUp)
            {
                currentStep--;
                if (currentStep < 0)
                {
                    currentStep = 1;
                    directionUp = true;
                }
            }
            else
            {
                currentStep++;
                const int seqLenD = static_cast<int> (currentSequence.size());
                if (currentStep >= seqLenD)
                {
                    currentStep = juce::jmax (0, seqLenD - 2);
                    directionUp = false;
                }
            }
            break;
            
        case Random:
        {
            const int seqLenR = static_cast<int> (currentSequence.size());
            if (seqLenR > 0)
            {
                static std::random_device rd;
                static std::mt19937 gen (rd());
                std::uniform_int_distribution<> dis (0, seqLenR - 1);
                currentStep = dis (gen);
            }
            break;
        }
            
        default:
            {
                const int seqLenDef = static_cast<int> (currentSequence.size());
                currentStep = seqLenDef > 0 ? (currentStep + 1) % seqLenDef : 0;
            }
            break;
    }
    
    return note;
}

std::vector<int> Arpeggiator::buildArpeggioSequence (const std::vector<int>& notes)
{
    if (notes.empty())
        return {};
    
    std::vector<int> sequence;
    std::vector<int> sortedNotes = notes;
    std::sort (sortedNotes.begin(), sortedNotes.end());
    
    // Build sequence with octave range
    for (int octave = 0; octave < octaveRange; ++octave)
    {
        for (int note : sortedNotes)
        {
            int noteWithOctave = note + (octave * 12);
            sequence.push_back (noteWithOctave);
        }
    }
    
    // Reverse for descending patterns
    if (currentPattern == Down || currentPattern == DownUp)
    {
        std::reverse (sequence.begin(), sequence.end());
    }
    
    return sequence;
}

std::vector<int> Arpeggiator::getChordNotes (int rootNote) const
{
    return getChordNotesForType (rootNote, currentChordType);
}

void Arpeggiator::getChordNotes (int rootNote, std::vector<int>& out) const
{
    getChordNotesForType (rootNote, currentChordType, out);
}

void Arpeggiator::getChordNotesForType (int rootNote, ChordType type, std::vector<int>& out) const
{
    out.clear();
    const int* intervals = nullptr;
    int n = 3;
    static const int major[]       = { 0, 4, 7 };
    static const int minor[]       = { 0, 3, 7 };
    static const int dim[]         = { 0, 3, 6 };
    static const int aug[]         = { 0, 4, 8 };
    static const int sus2[]        = { 0, 2, 7 };
    static const int sus4[]        = { 0, 5, 7 };
    static const int major7[]      = { 0, 4, 7, 11 };
    static const int minor7[]      = { 0, 3, 7, 10 };
    static const int dom7[]       = { 0, 4, 7, 10 };
    switch (type)
    {
        case Major:     intervals = major;   n = 3; break;
        case Minor:     intervals = minor;   n = 3; break;
        case Diminished: intervals = dim;   n = 3; break;
        case Augmented: intervals = aug;   n = 3; break;
        case Sus2:      intervals = sus2;   n = 3; break;
        case Sus4:      intervals = sus4;   n = 3; break;
        case Major7:    intervals = major7; n = 4; break;
        case Minor7:    intervals = minor7; n = 4; break;
        case Dominant7: intervals = dom7;   n = 4; break;
        default:        intervals = major;   n = 3; break;
    }
    for (int octave = 0; octave < octaveRange; ++octave)
        for (int i = 0; i < n; ++i)
            out.push_back (rootNote + intervals[i] + (octave * 12));
}

std::vector<int> Arpeggiator::getChordNotesForType (int rootNote, ChordType type) const
{
    std::vector<int> chord;
    int baseNote = rootNote % 12;
    
    switch (type)
    {
        case Major:
            chord = { baseNote, baseNote + 4, baseNote + 7 };
            break;
        case Minor:
            chord = { baseNote, baseNote + 3, baseNote + 7 };
            break;
        case Diminished:
            chord = { baseNote, baseNote + 3, baseNote + 6 };
            break;
        case Augmented:
            chord = { baseNote, baseNote + 4, baseNote + 8 };
            break;
        case Sus2:
            chord = { baseNote, baseNote + 2, baseNote + 7 };
            break;
        case Sus4:
            chord = { baseNote, baseNote + 5, baseNote + 7 };
            break;
        case Major7:
            chord = { baseNote, baseNote + 4, baseNote + 7, baseNote + 11 };
            break;
        case Minor7:
            chord = { baseNote, baseNote + 3, baseNote + 7, baseNote + 10 };
            break;
        case Dominant7:
            chord = { baseNote, baseNote + 4, baseNote + 7, baseNote + 10 };
            break;
        default:
            chord = { baseNote, baseNote + 4, baseNote + 7 };
            break;
    }
    
    std::vector<int> fullChord;
    for (int octave = 0; octave < octaveRange; ++octave)
    {
        for (int note : chord)
        {
            fullChord.push_back (rootNote + (note - baseNote) + (octave * 12));
        }
    }
    
    return fullChord;
}

bool Arpeggiator::isNoteInScale (int note, int root, int mode) const
{
    // Scale intervals (semitones from root)
    static const int majorScale[] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int minorScale[] = { 0, 2, 3, 5, 7, 8, 10 };
    static const int pentatonicMajor[] = { 0, 2, 4, 7, 9 };
    static const int pentatonicMinor[] = { 0, 3, 5, 7, 10 };
    
    int noteInOctave = note % 12;
    int rootInOctave = root % 12;
    int interval = (noteInOctave - rootInOctave + 12) % 12;
    
    const int* scale;
    int scaleSize;
    
    switch (mode)
    {
        case 0:  // Major
            scale = majorScale;
            scaleSize = 7;
            break;
        case 1:  // Minor
            scale = minorScale;
            scaleSize = 7;
            break;
        case 2:  // Pentatonic Major
            scale = pentatonicMajor;
            scaleSize = 5;
            break;
        case 3:  // Pentatonic Minor
            scale = pentatonicMinor;
            scaleSize = 5;
            break;
        default:
            scale = majorScale;
            scaleSize = 7;
            break;
    }
    
    for (int i = 0; i < scaleSize; ++i)
    {
        if (interval == scale[i])
            return true;
    }
    
    return false;
}

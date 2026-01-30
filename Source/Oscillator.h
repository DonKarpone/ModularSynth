/*
  ==============================================================================

    Oscillator.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>

//==============================================================================
/**
    High-quality anti-aliased oscillator with multiple waveform types.
    
    Uses BLEP (Band-Limited Step) method for sawtooth and square waves,
    and wavetable lookup for sine wave to ensure anti-aliasing at all frequencies.
    
    Thread-safe: All operations are lock-free and allocation-free.
*/
class Oscillator
{
public:
    //==============================================================================
    enum class Waveform
    {
        Sine = 0,
        Sawtooth,
        Square,
        Triangle,
        Mixed,  // Minimoog: Saw + Square
        numWaveforms
    };

    //==============================================================================
    Oscillator();
    ~Oscillator() = default;

    //==============================================================================
    /** Prepare the oscillator for playback at the given sample rate. */
    void prepare (double sampleRate);

    /** Set the waveform type. */
    void setWaveform (Waveform waveform);

    /** Set the frequency in Hz. */
    void setFrequency (double frequencyHz);

    /** Set the amplitude (0.0 to 1.0). */
    void setAmplitude (float amplitude);

    /** Reset the oscillator phase. */
    void reset();

    //==============================================================================
    /** Generate the next sample. Thread-safe, no allocations. */
    float getNextSample();

    /** Fill a buffer with samples. More efficient than calling getNextSample() in a loop. */
    void processBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

private:
    //==============================================================================
    // BLEP (Band-Limited Step) implementation for anti-aliasing
    static constexpr int blepTableSize = 1024;
    float blepTable[blepTableSize];
    bool blepTableInitialized = false;
    
    void initializeBlepTable();
    float polyBlep (double t);
    
    //==============================================================================
    // Waveform generation methods
    float generateSine();
    float generateSawtooth();
    float generateSquare();
    float generateTriangle();
    float generateMixed();

    //==============================================================================
    // State variables (all accessed only in audio thread)
    double sampleRate = 44100.0;
    double phase = 0.0;
    double phaseIncrement = 0.0;
    float amplitude = 1.0f;
    Waveform currentWaveform = Waveform::Sine;
    
    // For BLEP correction
    double lastPhase = 0.0;
    bool resetFlag = false;
    
    // Sine wavetable for high-quality sine generation
    static constexpr int sineTableSize = 4096;
    float sineTable[sineTableSize];
    bool sineTableInitialized = false;
    
    void initializeSineTable();
    float lookupSine (double phase);
};

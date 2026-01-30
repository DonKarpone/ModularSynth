/*
  ==============================================================================

    LFO.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Low Frequency Oscillator (LFO) for modulation.
    
    Generates periodic waveforms at low frequencies (typically 0.1 Hz to 20 Hz)
    for modulating other parameters like filter cutoff, pitch, or amplitude.
    
    Thread-safe: All operations are lock-free and allocation-free.
*/
class LFO
{
public:
    //==============================================================================
    enum class Waveform
    {
        Sine = 0,
        Triangle,
        Sawtooth,
        Square,
        SampleAndHold
    };
    
    //==============================================================================
    LFO();
    ~LFO() = default;

    //==============================================================================
    /** Prepare the LFO for playback at the given sample rate. */
    void prepare (double sampleRate);

    /** Set the LFO waveform. */
    void setWaveform (Waveform waveform);

    /** Set the LFO frequency in Hz (typically 0.1 to 20 Hz). */
    void setFrequency (float frequencyHz);

    /** Set the LFO depth/amplitude (0.0 to 1.0). */
    void setDepth (float depth);

    /** Reset the LFO phase. */
    void reset();

    //==============================================================================
    /** Get the next sample from the LFO. Returns value in range [-1.0, 1.0]. */
    float getNextSample();

    /** Get the next sample scaled by depth. Returns value in range [-depth, depth]. */
    float getNextSampleScaled();

private:
    //==============================================================================
    Waveform currentWaveform = Waveform::Sine;
    double sampleRate = 44100.0;
    double phase = 0.0;
    double phaseIncrement = 0.0;
    float frequency = 1.0f;
    float depth = 1.0f;
    
    // For Sample & Hold
    float lastSampleHoldValue = 0.0f;
    double sampleHoldCounter = 0.0;
    double sampleHoldPeriod = 0.0;
    
    // Helper methods
    void updatePhaseIncrement();
    float generateSine();
    float generateTriangle();
    float generateSawtooth();
    float generateSquare();
    float generateSampleAndHold();
};

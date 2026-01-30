/*
  ==============================================================================

    ADSREnvelope.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    High-quality ADSR envelope generator.
    
    Provides Attack, Decay, Sustain, Release stages for amplitude modulation.
    Uses sample-accurate timing and smooth transitions between stages.
    
    Thread-safe: All operations are lock-free and allocation-free.
*/
class ADSREnvelope
{
public:
    //==============================================================================
    ADSREnvelope();
    ~ADSREnvelope() = default;

    //==============================================================================
    /** Prepare the envelope for playback at the given sample rate. */
    void prepare (double sampleRate);

    /** Set attack time in seconds. */
    void setAttack (double attackSeconds);

    /** Set decay time in seconds. */
    void setDecay (double decaySeconds);

    /** Set sustain level (0.0 to 1.0). */
    void setSustain (float sustainLevel);

    /** Set release time in seconds. */
    void setRelease (double releaseSeconds);

    /** Trigger the envelope (note on). */
    void noteOn();

    /** Release the envelope (note off). */
    void noteOff();

    /** Reset the envelope to idle state. */
    void reset();

    /** Check if envelope is currently active (not idle). */
    bool isActive() const;

    //==============================================================================
    /** Get the next envelope value. Thread-safe, no allocations. */
    float getNextSample();
    
    /** Get the current envelope value without advancing. Thread-safe, no allocations. */
    float getCurrentValue() const { return currentValue; }

private:
    //==============================================================================
    enum class State
    {
        Idle,
        Attack,
        Decay,
        Sustain,
        Release
    };

    //==============================================================================
    // Parameters
    double sampleRate = 44100.0;
    double attackTime = 0.01;   // seconds
    double decayTime = 0.1;     // seconds
    float sustainLevel = 0.7f;  // 0.0 to 1.0
    double releaseTime = 0.2;   // seconds

    // State
    State currentState = State::Idle;
    float currentValue = 0.0f;
    
    // Increments per sample for each stage
    float attackIncrement = 0.0f;
    float decayIncrement = 0.0f;
    float releaseIncrement = 0.0f;
    
    // Helper methods
    void updateIncrements();
    float calculateIncrement (double timeInSeconds, float startValue, float endValue);
};

/*
  ==============================================================================

    ADSR envelope.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "ADSR envelope.h"

//==============================================================================
ADSREnvelope::ADSREnvelope()
{
    reset();
}

//==============================================================================
void ADSREnvelope::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    updateIncrements();
}

void ADSREnvelope::setAttack (double attackSeconds)
{
    attackTime = juce::jmax (0.001, attackSeconds);  // Minimum 1ms
    updateIncrements();
}

void ADSREnvelope::setDecay (double decaySeconds)
{
    decayTime = juce::jmax (0.001, decaySeconds);
    updateIncrements();
}

void ADSREnvelope::setSustain (float sustainLevelValue)
{
    sustainLevel = juce::jlimit (0.0f, 1.0f, sustainLevelValue);
}

void ADSREnvelope::setRelease (double releaseSeconds)
{
    releaseTime = juce::jmax (0.001, releaseSeconds);
    updateIncrements();
}

void ADSREnvelope::noteOn()
{
    currentState = State::Attack;
    // Start from current value (for legato) or 0.0
    if (currentValue < 0.001f)
        currentValue = 0.0f;
}

void ADSREnvelope::noteOff()
{
    if (currentState != State::Idle)
    {
        currentState = State::Release;
    }
}

void ADSREnvelope::reset()
{
    currentState = State::Idle;
    currentValue = 0.0f;
}

bool ADSREnvelope::isActive() const
{
    return currentState != State::Idle;
}

//==============================================================================
float ADSREnvelope::calculateIncrement (double timeInSeconds, float startValue, float endValue)
{
    if (timeInSeconds <= 0.0 || sampleRate <= 0.0)
        return 0.0f;
    
    double numSamples = timeInSeconds * sampleRate;
    if (numSamples < 1.0)
        numSamples = 1.0;
    
    return (endValue - startValue) / static_cast<float> (numSamples);
}

void ADSREnvelope::updateIncrements()
{
    // Attack: 0.0 -> 1.0
    attackIncrement = calculateIncrement (attackTime, 0.0f, 1.0f);
    
    // Decay: 1.0 -> sustainLevel
    decayIncrement = calculateIncrement (decayTime, 1.0f, sustainLevel);
    
    // Release: currentValue -> 0.0 (will be recalculated when noteOff is called)
    // For now, calculate from sustain level
    releaseIncrement = calculateIncrement (releaseTime, sustainLevel, 0.0f);
}

//==============================================================================
float ADSREnvelope::getNextSample()
{
    switch (currentState)
    {
        case State::Idle:
            currentValue = 0.0f;
            break;
            
        case State::Attack:
            currentValue += attackIncrement;
            if (currentValue >= 1.0f)
            {
                currentValue = 1.0f;
                currentState = State::Decay;
            }
            break;
            
        case State::Decay:
            currentValue += decayIncrement;
            if (currentValue <= sustainLevel)
            {
                currentValue = sustainLevel;
                currentState = State::Sustain;
            }
            break;
            
        case State::Sustain:
            // Hold at sustain level
            currentValue = sustainLevel;
            break;
            
        case State::Release:
        {
            // Recalculate release increment from current value
            float releaseInc = calculateIncrement (releaseTime, currentValue, 0.0f);
            currentValue += releaseInc;
            
            if (currentValue <= 0.0f)
            {
                currentValue = 0.0f;
                currentState = State::Idle;
            }
            break;
        }
    }
    
    return currentValue;
}

/*
  ==============================================================================

    LFO.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "LFO.h"
#include <cmath>

//==============================================================================
LFO::LFO()
{
    reset();
}

//==============================================================================
void LFO::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    updatePhaseIncrement();
    reset();
}

void LFO::setWaveform (Waveform waveform)
{
    currentWaveform = waveform;
}

void LFO::setFrequency (float frequencyHz)
{
    frequency = juce::jlimit (0.1f, 20.0f, frequencyHz);
    updatePhaseIncrement();
    
    // Update sample & hold period
    if (sampleRate > 0.0)
        sampleHoldPeriod = sampleRate / frequency;
}

void LFO::setDepth (float newDepth)
{
    depth = juce::jlimit (0.0f, 1.0f, newDepth);
}

void LFO::reset()
{
    phase = 0.0;
    lastSampleHoldValue = 0.0f;
    sampleHoldCounter = 0.0;
}

//==============================================================================
void LFO::updatePhaseIncrement()
{
    if (sampleRate > 0.0)
        phaseIncrement = (2.0 * juce::MathConstants<double>::pi * frequency) / sampleRate;
}

float LFO::getNextSample()
{
    float output = 0.0f;
    
    switch (currentWaveform)
    {
        case Waveform::Sine:
            output = generateSine();
            break;
        case Waveform::Triangle:
            output = generateTriangle();
            break;
        case Waveform::Sawtooth:
            output = generateSawtooth();
            break;
        case Waveform::Square:
            output = generateSquare();
            break;
        case Waveform::SampleAndHold:
            output = generateSampleAndHold();
            break;
    }
    
    // Update phase
    phase += phaseIncrement;
    if (phase >= 2.0 * juce::MathConstants<double>::pi)
        phase -= 2.0 * juce::MathConstants<double>::pi;
    
    return output;
}

float LFO::getNextSampleScaled()
{
    return getNextSample() * depth;
}

//==============================================================================
float LFO::generateSine()
{
    return static_cast<float> (std::sin (phase));
}

float LFO::generateTriangle()
{
    // Triangle wave: phase 0 to 2π maps to -1 to 1
    double normalizedPhase = phase / (2.0 * juce::MathConstants<double>::pi);
    
    if (normalizedPhase < 0.5)
        return static_cast<float> (4.0 * normalizedPhase - 1.0);
    else
        return static_cast<float> (3.0 - 4.0 * normalizedPhase);
}

float LFO::generateSawtooth()
{
    // Sawtooth: phase 0 to 2π maps to -1 to 1
    double normalizedPhase = phase / (2.0 * juce::MathConstants<double>::pi);
    return static_cast<float> (2.0 * normalizedPhase - 1.0);
}

float LFO::generateSquare()
{
    return (phase < juce::MathConstants<double>::pi) ? 1.0f : -1.0f;
}

float LFO::generateSampleAndHold()
{
    sampleHoldCounter += 1.0;
    
    if (sampleHoldCounter >= sampleHoldPeriod)
    {
        // Generate new random value
        lastSampleHoldValue = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
        sampleHoldCounter = 0.0;
    }
    
    return lastSampleHoldValue;
}

/*
  ==============================================================================

    LowPassFilter.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "LowPassFilter.h"
#include <cmath>

//==============================================================================
LowPassFilter::LowPassFilter()
{
    reset();
}

//==============================================================================
void LowPassFilter::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    smoothedCutoff = cutoffFrequency;  // sync on prepare
    updateCoefficients();
    reset();
}

void LowPassFilter::setCutoffFrequency (float cutoffHz)
{
    float target = juce::jlimit (20.0f, static_cast<float> (sampleRate * 0.5f), cutoffHz);
    cutoffFrequency = target;
    // Smooth toward target (reduces zipper when moving slider)
    const float alpha = 0.15f;  // per-block smoothing
    smoothedCutoff = smoothedCutoff + alpha * (target - smoothedCutoff);
    if (std::abs (smoothedCutoff - target) < 0.5f)
        smoothedCutoff = target;
    updateCoefficients();
}

void LowPassFilter::setFilterType (FilterType type)
{
    filterType = type;
    updateCoefficients();
}

void LowPassFilter::setResonance (float res)
{
    resonance = juce::jlimit (0.1f, 10.0f, res);
    updateCoefficients();
}

void LowPassFilter::reset()
{
    x1 = x2 = 0.0;
    y1 = y2 = 0.0;
}

//==============================================================================
void LowPassFilter::updateCoefficients()
{
    // Biquad filter coefficients
    // Using the standard biquad formulas for different filter types
    
    double w0 = 2.0 * juce::MathConstants<double>::pi * static_cast<double> (smoothedCutoff) / sampleRate;
    double cosw0 = std::cos (w0);
    double sinw0 = std::sin (w0);
    double alpha = sinw0 / (2.0 * resonance);
    
    double b0, b1, b2, a0, a1Val, a2Val;
    
    switch (filterType)
    {
        case FilterType::LowPass:
        {
            b0 = (1.0 - cosw0) / 2.0;
            b1 = 1.0 - cosw0;
            b2 = (1.0 - cosw0) / 2.0;
            a0 = 1.0 + alpha;
            a1Val = -2.0 * cosw0;
            a2Val = 1.0 - alpha;
            break;
        }
        
        case FilterType::HighPass:
        {
            b0 = (1.0 + cosw0) / 2.0;
            b1 = -(1.0 + cosw0);
            b2 = (1.0 + cosw0) / 2.0;
            a0 = 1.0 + alpha;
            a1Val = -2.0 * cosw0;
            a2Val = 1.0 - alpha;
            break;
        }
        
        case FilterType::BandPass:
        {
            b0 = sinw0 / 2.0;
            b1 = 0.0;
            b2 = -sinw0 / 2.0;
            a0 = 1.0 + alpha;
            a1Val = -2.0 * cosw0;
            a2Val = 1.0 - alpha;
            break;
        }
        
        case FilterType::Notch:
        {
            b0 = 1.0;
            b1 = -2.0 * cosw0;
            b2 = 1.0;
            a0 = 1.0 + alpha;
            a1Val = -2.0 * cosw0;
            a2Val = 1.0 - alpha;
            break;
        }
        
        default:
        {
            // Default to low-pass
            b0 = (1.0 - cosw0) / 2.0;
            b1 = 1.0 - cosw0;
            b2 = (1.0 - cosw0) / 2.0;
            a0 = 1.0 + alpha;
            a1Val = -2.0 * cosw0;
            a2Val = 1.0 - alpha;
            break;
        }
    }
    
    // Normalize coefficients (divide by a0)
    // a0 normalized = 1.0 (we don't store it)
    this->a1 = a1Val / a0;
    this->a2 = a2Val / a0;
    this->b1 = b1 / a0;
    this->b2 = b2 / a0;
    
    // Store normalized b0 for each filter type (used in processSample)
    this->b0Normalized = b0 / a0;
}

float LowPassFilter::processSample (float input)
{
    // Biquad filter: y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]
    // Coefficients are normalized (a0 = 1.0)
    
    double output = b0Normalized * input + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    
    // Update delay line
    x2 = x1;
    x1 = input;
    y2 = y1;
    y1 = output;
    
    return static_cast<float> (output);
}

void LowPassFilter::processBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    auto* channelData = buffer.getWritePointer (0, startSample);
    
    for (int i = 0; i < numSamples; ++i)
    {
        channelData[i] = processSample (channelData[i]);
    }
    
    // Copy to other channels if stereo
    if (buffer.getNumChannels() > 1)
    {
        buffer.copyFrom (1, startSample, buffer, 0, startSample, numSamples);
    }
}

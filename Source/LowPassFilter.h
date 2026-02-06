/*
  ==============================================================================

    LowPassFilter.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    High-quality biquad filter supporting multiple filter types.
    
    Supports: Low-Pass (LPF), High-Pass (HPF), Band-Pass (BPF), and Notch filters.
    Uses the standard biquad filter structure for smooth, musical filtering.
    Thread-safe: All operations are lock-free and allocation-free.
*/
class LowPassFilter
{
public:
    //==============================================================================
    enum class FilterType
    {
        LowPass = 0,
        HighPass,
        BandPass,
        Notch
    };
    
    //==============================================================================
    LowPassFilter();
    ~LowPassFilter() = default;

    //==============================================================================
    /** Prepare the filter for playback at the given sample rate. */
    void prepare (double sampleRate);

    /** Set filter type. */
    void setFilterType (FilterType type);

    /** Set cutoff frequency in Hz. */
    void setCutoffFrequency (float cutoffHz);

    /** Set resonance (Q factor). Range: 0.1 to 10.0. */
    void setResonance (float resonance);

    /** Reset the filter state. */
    void reset();

    //==============================================================================
    /** Process a single sample. Thread-safe, no allocations. */
    float processSample (float input);

    /** Process a buffer of samples. */
    void processBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

private:
    //==============================================================================
    // Filter coefficients (normalized, a0 = 1.0)
    double a1 = 0.0, a2 = 0.0;
    double b0Normalized = 0.0, b1 = 0.0, b2 = 0.0;
    
    // Filter state (delay line)
    double x1 = 0.0, x2 = 0.0;  // Input history
    double y1 = 0.0, y2 = 0.0;  // Output history
    
    // Parameters
    double sampleRate = 44100.0;
    FilterType filterType = FilterType::LowPass;
    float cutoffFrequency = 10000.0f;
    float smoothedCutoff = 10000.0f;  // for zipper-free parameter changes
    float resonance = 1.0f;
    
    // Helper method
    void updateCoefficients();
};

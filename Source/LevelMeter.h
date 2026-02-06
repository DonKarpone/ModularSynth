/*
  ==============================================================================

    LevelMeter.h
    Created: 5 Feb 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
/**
    Stereo level meter with dB scale, peak hold, and balance indicator.
    Uses space to the right of arpeggiator and master output area.
*/
class LevelMeter : public juce::Component,
                   public juce::Timer
{
public:
    LevelMeter();
    ~LevelMeter() override = default;

    /** Set levels (0..1 linear, L and R). Call from message thread. */
    void setLevels (float levelL, float levelR);
    /** Set peak hold levels (0..1 linear). */
    void setPeakHold (float peakL, float peakR);
    /** Set overload count (clipping). */
    void setOverloadCount (int count) { overloadCount = count; }

    void paint (juce::Graphics& g) override;
    void timerCallback() override;

private:
    static float linearToDb (float linear);
    juce::Colour getMeterColour (float db) const;

    float levelL = 0.0f;
    float levelR = 0.0f;
    float peakHoldL = 0.0f;
    float peakHoldR = 0.0f;
    int overloadCount = 0;

    static constexpr float kMinDb = -60.0f;
    static constexpr float kMaxDb = 20.0f;
};

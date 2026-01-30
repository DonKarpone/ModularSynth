/*
  ==============================================================================

    EnvelopeDisplay.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Visual display component for ADSR envelope curve.
    
    Shows the envelope shape based on Attack, Decay, Sustain, and Release parameters.
*/
class EnvelopeDisplay : public juce::Component,
                        public juce::Timer
{
public:
    //==============================================================================
    EnvelopeDisplay();
    ~EnvelopeDisplay() override = default;

    //==============================================================================
    void paint (juce::Graphics& g) override;
    void resized() override;
    
    //==============================================================================
    /** Update envelope parameters (in seconds and percentage). */
    void setEnvelopeParameters (float attack, float decay, float sustain, float release);
    
    /** Set if envelope should be animated (triggered). */
    void setTriggered (bool triggered) { isTriggered = triggered; }

private:
    //==============================================================================
    void timerCallback() override;
    
    // Envelope parameters
    float attackTime = 0.0f;   // seconds
    float decayTime = 0.5f;    // seconds
    float sustainLevel = 50.0f; // percentage (0-100)
    float releaseTime = 0.3f;  // seconds
    
    // Animation state
    bool isTriggered = false;
    float animationTime = 0.0f;
    float totalEnvelopeTime = 0.0f;
    
    // Visual parameters
    juce::Colour envelopeColour = juce::Colour (0xff4a90e2);
    juce::Colour gridColour = juce::Colour (0xff3a3a3a);
    juce::Colour backgroundColour = juce::Colour (0xff1a1a1a);
    
    // Helper method to calculate envelope value at given time
    float getEnvelopeValueAtTime (float time) const;
};

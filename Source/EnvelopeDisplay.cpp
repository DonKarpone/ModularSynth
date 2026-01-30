/*
  ==============================================================================

    EnvelopeDisplay.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "EnvelopeDisplay.h"
#include <algorithm>
#include <cmath>

//==============================================================================
EnvelopeDisplay::EnvelopeDisplay()
{
    setEnvelopeParameters (0.0f, 0.5f, 50.0f, 0.3f);
    startTimer (16);  // ~60 FPS
}

void EnvelopeDisplay::setEnvelopeParameters (float attack, float decay, float sustain, float release)
{
    attackTime = juce::jmax (0.0f, attack);
    decayTime = juce::jmax (0.0f, decay);
    sustainLevel = juce::jlimit (0.0f, 100.0f, sustain);
    releaseTime = juce::jmax (0.0f, release);
    
    // Calculate total envelope time for display
    totalEnvelopeTime = attackTime + decayTime + releaseTime + 0.5f;  // Add some padding
    totalEnvelopeTime = juce::jmax (1.0f, totalEnvelopeTime);  // Minimum 1 second display
    
    repaint();
}

void EnvelopeDisplay::timerCallback()
{
    if (isTriggered)
    {
        animationTime += 0.016f;  // ~60 FPS
        
        // Reset animation after envelope completes
        if (animationTime > totalEnvelopeTime)
        {
            animationTime = 0.0f;
            isTriggered = false;
        }
        
        repaint();
    }
}

float EnvelopeDisplay::getEnvelopeValueAtTime (float time) const
{
    if (time < 0.0f)
        return 0.0f;
    
    // Attack phase
    if (time < attackTime)
    {
        if (attackTime > 0.0f)
            return (time / attackTime) * 100.0f;  // 0 to 100%
        return 100.0f;
    }
    
    // Decay phase
    float decayStartTime = attackTime;
    float decayEndTime = attackTime + decayTime;
    if (time < decayEndTime)
    {
        if (decayTime > 0.0f)
        {
            float decayProgress = (time - decayStartTime) / decayTime;
            return 100.0f - (decayProgress * (100.0f - sustainLevel));  // 100% to sustain
        }
        return sustainLevel;
    }
    
    // Sustain phase
    float sustainEndTime = decayEndTime;
    if (time < sustainEndTime + 0.5f)  // Hold sustain for 0.5 seconds
    {
        return sustainLevel;
    }
    
    // Release phase
    float releaseStartTime = sustainEndTime + 0.5f;
    float releaseEndTime = releaseStartTime + releaseTime;
    if (time < releaseEndTime)
    {
        if (releaseTime > 0.0f)
        {
            float releaseProgress = (time - releaseStartTime) / releaseTime;
            return sustainLevel * (1.0f - releaseProgress);  // sustain to 0%
        }
        return 0.0f;
    }
    
    // After release
    return 0.0f;
}

void EnvelopeDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    
    // Draw background
    g.setColour (backgroundColour);
    g.fillRoundedRectangle (bounds, 3.0f);
    
    // Draw border
    g.setColour (gridColour);
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
    
    // Draw grid
    g.setColour (gridColour.withAlpha (0.3f));
    
    // Horizontal grid lines (amplitude)
    for (int i = 0; i <= 4; ++i)
    {
        float y = bounds.getY() + (bounds.getHeight() * i / 4.0f);
        g.drawHorizontalLine (static_cast<int> (y), bounds.getX(), bounds.getRight());
    }
    
    // Vertical grid lines (time)
    for (int i = 0; i <= 4; ++i)
    {
        float x = bounds.getX() + (bounds.getWidth() * i / 4.0f);
        g.drawVerticalLine (static_cast<int> (x), bounds.getY(), bounds.getBottom());
    }
    
    // Draw envelope curve
    g.setColour (envelopeColour);
    juce::Path envelopePath;
    
    const int numPoints = static_cast<int> (bounds.getWidth());
    bool pathStarted = false;
    
    for (int i = 0; i < numPoints; ++i)
    {
        float normalizedTime = static_cast<float> (i) / static_cast<float> (numPoints - 1);
        float time = normalizedTime * totalEnvelopeTime;
        float envelopeValue = getEnvelopeValueAtTime (time);
        
        // Convert envelope value (0-100%) to y coordinate (inverted: 0% at bottom, 100% at top)
        float y = bounds.getBottom() - (bounds.getHeight() * envelopeValue / 100.0f);
        float x = bounds.getX() + (bounds.getWidth() * normalizedTime);
        
        if (!pathStarted)
        {
            envelopePath.startNewSubPath (x, y);
            pathStarted = true;
        }
        else
        {
            envelopePath.lineTo (x, y);
        }
    }
    
    // Draw the path with a thicker line
    g.strokePath (envelopePath, juce::PathStrokeType (2.0f));
    
    // Draw animated cursor if triggered
    if (isTriggered && animationTime < totalEnvelopeTime)
    {
        float normalizedTime = animationTime / totalEnvelopeTime;
        float envelopeValue = getEnvelopeValueAtTime (animationTime);
        
        float x = bounds.getX() + (bounds.getWidth() * normalizedTime);
        float y = bounds.getBottom() - (bounds.getHeight() * envelopeValue / 100.0f);
        
        // Draw cursor line
        g.setColour (envelopeColour.withAlpha (0.5f));
        g.drawVerticalLine (static_cast<int> (x), bounds.getY(), bounds.getBottom());
        
        // Draw cursor point
        g.setColour (envelopeColour);
        g.fillEllipse (x - 4.0f, y - 4.0f, 8.0f, 8.0f);
    }
    
    // Draw labels
    g.setColour (juce::Colours::lightgrey.withAlpha (0.7f));
    g.setFont (juce::Font (juce::FontOptions().withHeight (9.0f)));
    
    // Time labels
    g.drawText ("0s", bounds.getX() + 2, bounds.getBottom() - 15, 30, 12, juce::Justification::left);
    g.drawText (juce::String (totalEnvelopeTime, 1) + "s", 
                bounds.getRight() - 35, bounds.getBottom() - 15, 30, 12, juce::Justification::right);
    
    // Amplitude labels
    g.drawText ("100%", bounds.getX() + 2, bounds.getY() + 2, 40, 12, juce::Justification::left);
    g.drawText ("0%", bounds.getX() + 2, bounds.getBottom() - 15, 30, 12, juce::Justification::left);
}

void EnvelopeDisplay::resized()
{
    repaint();
}

/*
  ==============================================================================

    WaveformSelector.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "WaveformSelector.h"
#include <cmath>

//==============================================================================
WaveformSelector::WaveformSelector()
{
    // Component already handles mouse events
}

void WaveformSelector::setSelectedWaveform (int index)
{
    index = juce::jlimit (0, 4, index);  // 5 waves: Sine, Saw, Square, Tri, Mixed
    
    if (selectedIndex != index)
    {
        selectedIndex = index;
        repaint();
        
        if (onWaveformChanged)
            onWaveformChanged (index);
    }
}

float WaveformSelector::getAngleFromIndex (int index) const
{
    // 5 positions (Minimoog): top (0), then clockwise
    const float angleStep = juce::MathConstants<float>::twoPi / 5.0f;
    const float startAngle = -juce::MathConstants<float>::halfPi;  // Top position
    return startAngle + index * angleStep;
}

int WaveformSelector::getIndexFromAngle (float angle) const
{
    // Normalize angle to 0-2π
    while (angle < 0) angle += juce::MathConstants<float>::twoPi;
    while (angle >= juce::MathConstants<float>::twoPi) angle -= juce::MathConstants<float>::twoPi;
    
    // Convert to index (5 positions)
    const float angleStep = juce::MathConstants<float>::twoPi / 5.0f;
    const float startAngle = -juce::MathConstants<float>::halfPi;
    
    float normalizedAngle = angle - startAngle;
    if (normalizedAngle < 0) normalizedAngle += juce::MathConstants<float>::twoPi;
    
    int index = static_cast<int> (std::round (normalizedAngle / angleStep)) % 5;
    return juce::jlimit (0, 4, index);
}

void WaveformSelector::drawWaveformIcon (juce::Graphics& g, juce::Rectangle<float> bounds, int waveformIndex)
{
    g.setColour (waveformLineColour);
    juce::Path path;
    
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float width = bounds.getWidth() * 0.7f;
    float height = bounds.getHeight() * 0.4f;
    
    switch (waveformIndex)
    {
        case 0: // Sine
        {
            path.startNewSubPath (centerX - width/2, centerY);
            for (int i = 0; i <= 20; ++i)
            {
                float x = centerX - width/2 + (width * i / 20.0f);
                float y = centerY + height * std::sin (i * juce::MathConstants<float>::twoPi / 20.0f);
                path.lineTo (x, y);
            }
            break;
        }
        case 1: // Sawtooth
        {
            path.startNewSubPath (centerX - width/2, centerY - height/2);
            path.lineTo (centerX + width/2, centerY + height/2);
            path.lineTo (centerX + width/2, centerY - height/2);
            break;
        }
        case 2: // Square
        {
            path.startNewSubPath (centerX - width/2, centerY - height/2);
            path.lineTo (centerX - width/4, centerY - height/2);
            path.lineTo (centerX - width/4, centerY + height/2);
            path.lineTo (centerX + width/4, centerY + height/2);
            path.lineTo (centerX + width/4, centerY - height/2);
            path.lineTo (centerX + width/2, centerY - height/2);
            break;
        }
        case 3: // Triangle
        {
            path.startNewSubPath (centerX - width/2, centerY + height/2);
            path.lineTo (centerX, centerY - height/2);
            path.lineTo (centerX + width/2, centerY + height/2);
            break;
        }
        case 4: // Mixed (Saw + Square)
        {
            path.startNewSubPath (centerX - width/2, centerY - height/2);
            path.lineTo (centerX, centerY + height/2);
            path.lineTo (centerX + width/2, centerY - height/2);
            path.lineTo (centerX + width/2, centerY + height/2);
            break;
        }
    }
    
    g.strokePath (path, juce::PathStrokeType (1.5f));
}

void WaveformSelector::mouseDown (const juce::MouseEvent& e)
{
    auto pos = e.getPosition().toFloat() - centerPoint;
    float angle = std::atan2 (pos.y, pos.x);
    int newIndex = getIndexFromAngle (angle);
    setSelectedWaveform (newIndex);
}

void WaveformSelector::mouseDrag (const juce::MouseEvent& e)
{
    auto pos = e.getPosition().toFloat() - centerPoint;
    float angle = std::atan2 (pos.y, pos.x);
    int newIndex = getIndexFromAngle (angle);
    setSelectedWaveform (newIndex);
}

void WaveformSelector::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    centerPoint = bounds.getCentre();
    // Make it the same size as knobs - use most of the available space
    float availableSize = juce::jmin (bounds.getWidth(), bounds.getHeight());
    radius = availableSize * 0.4f;  // Slightly larger to match knob size
    
    // Draw outer ring (knob body)
    float knobRadius = radius * 0.8f;
    g.setColour (knobColour);
    g.fillEllipse (centerPoint.x - knobRadius, centerPoint.y - knobRadius, 
                   knobRadius * 2, knobRadius * 2);
    
    // Draw selected indicator ring
    g.setColour (knobSelectedColour);
    g.drawEllipse (centerPoint.x - knobRadius, centerPoint.y - knobRadius, 
                   knobRadius * 2, knobRadius * 2, 2.0f);
    
    // Draw 5 waveform icons around the circle (Minimoog)
    const float iconSize = radius * 0.4f;
    const float iconRadius = radius * 1.15f;
    
    for (int i = 0; i < 5; ++i)
    {
        float angle = getAngleFromIndex (i);
        float iconX = centerPoint.x + std::cos (angle) * iconRadius - iconSize / 2;
        float iconY = centerPoint.y + std::sin (angle) * iconRadius - iconSize / 2;
        
        auto iconBounds = juce::Rectangle<float> (iconX, iconY, iconSize, iconSize);
        bool isSelected = (i == selectedIndex);
        
        // Draw waveform icon (стрелок достаточно, лампочку не рисуем)
        g.setColour (isSelected ? selectedTextColour : textColour);
        drawWaveformIcon (g, iconBounds, i);
    }
    
    // Draw center indicator (pointer)
    float pointerAngle = getAngleFromIndex (selectedIndex);
    float pointerLength = knobRadius * 0.6f;
    juce::Point<float> pointerEnd (centerPoint.x + std::cos (pointerAngle) * pointerLength,
                                   centerPoint.y + std::sin (pointerAngle) * pointerLength);
    
    g.setColour (indicatorColour);
    g.drawLine (centerPoint.x, centerPoint.y, pointerEnd.x, pointerEnd.y, 2.0f);
    
    // Draw center dot
    g.fillEllipse (centerPoint.x - 3, centerPoint.y - 3, 6, 6);
}

void WaveformSelector::resized()
{
    // Component handles its own layout in paint()
}

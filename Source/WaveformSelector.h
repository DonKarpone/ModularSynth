/*
  ==============================================================================

    WaveformSelector.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Waveform selector with rotary switch and visual waveform symbols (Nord Stage style).
    
    Shows 4 waveform options as a circular rotary switch with waveform icons.
*/
class WaveformSelector : public juce::Component
{
public:
    //==============================================================================
    WaveformSelector();
    ~WaveformSelector() override = default;

    //==============================================================================
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    
    //==============================================================================
    /** Set the selected waveform index (0-4: Sine, Saw, Square, Tri, Mixed — Minimoog 5 waves). */
    void setSelectedWaveform (int index);
    
    /** Get the selected waveform index. */
    int getSelectedWaveform() const { return selectedIndex; }
    
    //==============================================================================
    /** Callback when waveform selection changes. */
    std::function<void(int)> onWaveformChanged;

private:
    //==============================================================================
    int getIndexFromAngle (float angle) const;
    float getAngleFromIndex (int index) const;
    void drawWaveformIcon (juce::Graphics& g, juce::Rectangle<float> bounds, int waveformIndex);
    
    int selectedIndex = 0;  // 0=Sine, 1=Saw, 2=Square, 3=Tri, 4=Mixed (Minimoog 5 waves)
    
    juce::StringArray waveformNames = { "Sine", "Saw", "Square", "Tri", "Mix" };
    
    // Visual parameters
    juce::Colour knobColour = juce::Colour (0xff3a3a3a);  // Dark knob
    juce::Colour knobSelectedColour = juce::Colour (0xff4a90e2);  // Blue when selected
    juce::Colour indicatorColour = juce::Colour (0xff00ff00);  // Green LED indicator
    juce::Colour textColour = juce::Colours::lightgrey;
    juce::Colour selectedTextColour = juce::Colours::white;
    juce::Colour waveformLineColour = juce::Colour (0xffe0e0e0);
    
    juce::Point<float> centerPoint;
    float radius = 0.0f;
};

/*
  ==============================================================================

    HardwareLookAndFeel.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

    LookAndFeel в стиле «железо» — крутилки и фейдеры под панели chassisDark/panelFill.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
class HardwareLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HardwareLookAndFeel() = default;

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    // Палитра: панели, фейдер Master (Minimoog: тёмно-серый/чёрный мат)
    static constexpr uint32_t panelFillVal       = 0xff1a1c20;
    static constexpr uint32_t panelBorderVal     = 0xff121418;
    static constexpr uint32_t panelHighlightVal  = 0xff2a2e34;
    static constexpr uint32_t metalStripVal      = 0xff242830;
    // --- Rotary knob: Minimoog — чёрный пластик, белая линия-указатель, белые деления ---
    static constexpr uint32_t knobBodyTopVal    = 0xff383a3e;   // верх корпуса (чуть светлее)
    static constexpr uint32_t knobBodyMidVal    = 0xff202224;
    static constexpr uint32_t knobBodyBottomVal = 0xff0c0d0e;   // низ/тень
    static constexpr uint32_t knobRimVal        = 0xff181a1c;   // обод (bezel)
    static constexpr uint32_t knobPointerVal    = 0xffffffff;   // белая линия указателя
    static constexpr uint32_t knobMetallicVal   = 0xffa8acb4;   // металлический (кольцо, указатель, шкала)
    static constexpr uint32_t knobScaleVal      = 0xffe0e2e4;   // белые/светлые деления шкалы
    static constexpr uint32_t knobAccentVal     = 0xffc83030;
    static constexpr uint32_t sliderTrackVal   = 0xff4a90e2;
    static constexpr uint32_t sliderThumbVal   = 0xff6aa8f0;
    // Toggle: Minimoog — вертикальный чёрный переключатель, зелёный кончик при ON
    static constexpr uint32_t toggleBodyVal     = 0xff1a1c1e;
    static constexpr uint32_t toggleOnVal      = 0xff28a828;
    static constexpr uint32_t toggleOffVal     = 0xff505458;
};

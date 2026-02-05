/*
  ==============================================================================

    HardwareLookAndFeel.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "HardwareLookAndFeel.h"
#include <cmath>

//==============================================================================
void HardwareLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                            juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (1.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();

    // Шкала вокруг ручки: Minimoog — белые/светлые деления и подписи MIN/MAX
    const float scaleRadius = radius * 1.18f;
    const float scaleOuter = scaleRadius + juce::jmin (4.0f, radius * 0.2f);
    g.setColour (juce::Colour (knobScaleVal).withAlpha (0.5f));
    g.drawEllipse (cx - scaleOuter, cy - scaleOuter, scaleOuter * 2.0f, scaleOuter * 2.0f, 1.0f);
    const int numTicks = 48;
    for (int i = 0; i < numTicks; ++i)
    {
        float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (static_cast<float> (i) / (numTicks - 1));
        float sina = std::sin (a);
        float cosa = -std::cos (a);
        bool major = (i % 12 == 0);
        float r0 = major ? scaleRadius : scaleRadius + 1.0f;
        float r1 = scaleOuter;
        g.setColour (major ? juce::Colour (knobScaleVal) : juce::Colour (knobScaleVal).withAlpha (0.7f));
        g.drawLine (cx + r0 * sina, cy + r0 * cosa, cx + r1 * sina, cy + r1 * cosa, major ? 1.2f : 0.8f);
    }
    g.setColour (juce::Colour (knobScaleVal));
    g.setFont (juce::Font (juce::FontOptions().withHeight (9.0f)));
    g.drawText ("MIN", cx - scaleOuter - 18, cy + scaleRadius - 4, 16, 12, juce::Justification::centredLeft);
    g.drawText ("MAX", cx + scaleOuter + 2, cy + scaleRadius - 4, 18, 12, juce::Justification::centredLeft);

    // Тень под ручкой
    const float shadowOffset = 2.2f;
    g.setColour (juce::Colour (0x40000000));
    g.fillEllipse (cx - radius + shadowOffset, cy - radius + shadowOffset, radius * 2.0f, radius * 2.0f);

    // Корпус: Minimoog — чёрный пластик (градиент сверху вниз)
    juce::Colour bodyTop (knobBodyTopVal);
    juce::Colour bodyMid (knobBodyMidVal);
    juce::Colour bodyBottom (knobBodyBottomVal);
    juce::ColourGradient bodyGrad (bodyTop, cx, cy - radius * 0.6f,
                                   bodyBottom, cx, cy + radius, false);
    bodyGrad.addColour (0.5f, bodyMid);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    const float rimThick = juce::jmax (1.2f, radius * 0.07f);
    g.setColour (juce::Colour (knobRimVal));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, rimThick);

    // Указатель: Minimoog — белая линия от центра к краю (не точка)
    const float angle = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * sliderPos;
    const float lineInner = radius * 0.25f;
    const float lineOuter = radius * 0.88f;
    float sinA = std::sin (angle), cosA = -std::cos (angle);
    g.setColour (juce::Colour (knobPointerVal));
    g.drawLine (cx + lineInner * sinA, cy + lineInner * cosA, cx + lineOuter * sinA, cy + lineOuter * cosA, 2.0f);

    // Центр — тёмный круг (внутренняя «шайба»)
    const float screwR = radius * 0.30f;
    g.setColour (juce::Colour (knobRimVal));
    g.fillEllipse (cx - screwR, cy - screwR, screwR * 2.0f, screwR * 2.0f);
    g.setColour (juce::Colour (panelBorderVal));
    g.drawEllipse (cx - screwR, cy - screwR, screwR * 2.0f, screwR * 2.0f, 0.5f);
}

//==============================================================================
void HardwareLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float minSliderPos, float maxSliderPos,
                                            const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (1.0f);
    const bool horizontal = (width > height);

    if (horizontal)
    {
        // Горизонтальный трек (если понадобится)
        const float trackH = juce::jmin (8.0f, bounds.getHeight() * 0.4f);
        auto track = bounds.reduced (0, (bounds.getHeight() - trackH) * 0.5f);
        g.setColour (juce::Colour (panelFillVal));
        g.fillRoundedRectangle (track, trackH * 0.5f);
        g.setColour (juce::Colour (panelBorderVal));
        g.drawRoundedRectangle (track, trackH * 0.5f, 0.8f);
        const float thumbW = 12.0f;
        const float thumbX = juce::jlimit (track.getX(), track.getRight() - thumbW, sliderPos - thumbW * 0.5f);
        g.setColour (juce::Colour (sliderTrackVal));
        g.fillRoundedRectangle (thumbX, track.getY() - 2.0f, thumbW, trackH + 4.0f, 3.0f);
    }
    else
    {
        auto id = slider.getComponentID();
        if (id == "pitchWheel" || id == "modWheel" || id == "pitchBend")
        {
            // Minimoog: рычаги Pitch Bend и Mod — чёрный корпус, серебристые вертикальные полосы (кончики), утопленная панель
            const float corner = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.25f;
            // Фон «утопленной» панели (чуть темнее)
            g.setColour (juce::Colour (0xff0c0d0e));
            g.fillRoundedRectangle (bounds.expanded (1.0f), corner + 1.0f);
            // Корпус рычага: чёрный
            g.setColour (juce::Colour (0xff1a1c1e));
            g.fillRoundedRectangle (bounds, corner);
            // Две вертикальные серебристые полосы (металлические кончики рычага)
            const float stripW = bounds.getWidth() * 0.22f;
            juce::Colour silverTip (0xffb0b4b8);
            g.setColour (silverTip);
            g.fillRoundedRectangle (bounds.getX() + 1.0f, bounds.getY(), stripW, bounds.getHeight(), corner * 0.5f);
            g.fillRoundedRectangle (bounds.getRight() - stripW - 1.0f, bounds.getY(), stripW, bounds.getHeight(), corner * 0.5f);
            // Тонкая текстура (горизонтальные линии)
            g.setColour (juce::Colour (0x12383840));
            for (int i = 1; i < 8; ++i)
            {
                float yy = bounds.getY() + bounds.getHeight() * (static_cast<float> (i) / 8.0f);
                g.drawHorizontalLine (juce::roundToInt (yy), bounds.getX() + stripW + 2.0f, bounds.getRight() - stripW - 2.0f);
            }
            // Белая полоска-указатель (текущая позиция)
            const float indicatorH = juce::jmax (3.0f, bounds.getHeight() * 0.04f);
            const float indicatorY = juce::jlimit (bounds.getY() + indicatorH * 0.5f, bounds.getBottom() - indicatorH * 0.5f, sliderPos - indicatorH * 0.5f);
            const float margin = bounds.getWidth() * 0.15f;
            g.setColour (juce::Colours::white);
            g.fillRoundedRectangle (bounds.getX() + margin, indicatorY, bounds.getWidth() - margin * 2.0f, indicatorH, indicatorH * 0.5f);
            g.setColour (juce::Colour (0xff808488));
            g.drawRoundedRectangle (bounds.getX() + margin, indicatorY, bounds.getWidth() - margin * 2.0f, indicatorH, indicatorH * 0.5f, 0.5f);
            g.setColour (juce::Colour (panelBorderVal));
            g.drawRoundedRectangle (bounds, corner, 0.8f);
        }
        else
        {
            // Вертикальный фейдер (Master и др.)
            const float trackW = juce::jmin (12.0f, bounds.getWidth() * 0.5f);
            auto track = bounds.reduced ((bounds.getWidth() - trackW) * 0.5f, 4.0f);
            g.setColour (juce::Colour (panelFillVal));
            g.fillRoundedRectangle (track, 4.0f);
            g.setColour (juce::Colour (panelBorderVal));
            g.drawRoundedRectangle (track, 4.0f, 0.8f);
            const float fillH = track.getBottom() - sliderPos;
            if (fillH > 1.0f)
            {
                g.setColour (juce::Colour (sliderTrackVal));
                g.fillRoundedRectangle (track.getX(), sliderPos, track.getWidth(), fillH, 4.0f);
            }
            const float thumbR = 7.0f;
            const float thumbY = juce::jlimit (track.getY(), track.getBottom() - 1.0f, sliderPos - thumbR);
            g.setColour (juce::Colour (sliderThumbVal));
            g.fillEllipse (track.getCentreX() - thumbR, thumbY, thumbR * 2.0f, thumbR * 2.0f);
            g.setColour (juce::Colour (panelBorderVal));
            g.drawEllipse (track.getCentreX() - thumbR, thumbY, thumbR * 2.0f, thumbR * 2.0f, 0.8f);
        }
    }
}

//==============================================================================
void HardwareLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto id = button.getComponentID();
    if (id == "a440")
    {
        // A-440: тёмная кнопка в тон панели
        auto r = button.getLocalBounds().toFloat().reduced (1.0f);
        juce::Colour fillCol (0xff2a2e34);
        if (shouldDrawButtonAsDown)   fillCol = juce::Colour (0xff1a1c20);
        if (shouldDrawButtonAsHighlighted) fillCol = juce::Colour (0xff363a42);
        g.setColour (fillCol);
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (juce::Colour (0xff404448));
        g.drawRoundedRectangle (r, 3.0f, 0.8f);
        return;
    }
    LookAndFeel_V4::drawButtonBackground (g, button, backgroundColour, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
}

//==============================================================================
void HardwareLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto id = button.getComponentID();
    if (id == "a440")
    {
        g.setColour (juce::Colour (0xffb0b4b8));
        g.setFont (juce::Font (juce::FontOptions().withHeight (10.0f)));
        g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
        return;
    }
    if (id != "savePreset" && id != "loadPreset")
    {
        LookAndFeel_V4::drawButtonText (g, button, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
        return;
    }
    // Иконка дискеты (Save/Load): корпус + язычок сверху
    auto r = button.getLocalBounds().toFloat().reduced (2.0f);
    float s = juce::jmin (r.getWidth(), r.getHeight());
    float pad = s * 0.1f;
    float bodyW = s - pad * 2.0f, bodyH = s - pad * 2.0f;
    float x0 = r.getX() + (r.getWidth() - bodyW) * 0.5f;
    float y0 = r.getY() + (r.getHeight() - bodyH) * 0.5f;
    juce::Path floppy;
    floppy.addRoundedRectangle (x0, y0, bodyW, bodyH, bodyW * 0.12f);
    float tabW = bodyW * 0.45f, tabH = bodyH * 0.18f;
    floppy.addRectangle (x0 + (bodyW - tabW) * 0.5f, y0, tabW, tabH);
    g.setColour (button.findColour (juce::TextButton::textColourOffId));
    g.fillPath (floppy);
    float holeSz = bodyW * 0.22f;
    g.setColour (button.findColour (juce::TextButton::buttonColourId));
    g.fillEllipse (x0 + bodyW * 0.5f - holeSz * 0.5f, y0 + bodyH * 0.55f - holeSz * 0.5f, holeSz, holeSz);
    g.setColour (juce::Colour (panelBorderVal));
    g.strokePath (floppy, juce::PathStrokeType (0.8f));
}

//==============================================================================
void HardwareLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                             bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    if (button.getComponentID() == "a440")
    {
        // A-440: тёмная кнопка в тон панели; при ON — чуть светлее, надпись зелёная
        auto r = button.getLocalBounds().toFloat().reduced (1.0f);
        juce::Colour fillCol (0xff2a2e34);
        if (button.getToggleState())       fillCol = juce::Colour (0xff363a42);
        if (shouldDrawButtonAsDown)        fillCol = juce::Colour (0xff1a1c20);
        if (shouldDrawButtonAsHighlighted) fillCol = juce::Colour (0xff404448);
        g.setColour (fillCol);
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (juce::Colour (0xff404448));
        g.drawRoundedRectangle (r, 3.0f, 0.8f);
        g.setColour (button.getToggleState() ? juce::Colour (0xff90e24a) : button.findColour (juce::ToggleButton::textColourId).withAlpha (1.0f));
        g.setFont (juce::Font (juce::FontOptions().withHeight (10.0f)));
        g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
        return;
    }
    auto fullR = button.getLocalBounds().toFloat().reduced (1.0f);
    const float corner = 3.0f;
    const bool hasText = button.getButtonText().isNotEmpty();
    float toggleW = fullR.getWidth();
    juce::Rectangle<float> r = fullR;
    if (hasText)
    {
        toggleW = juce::jmin (24.0f, fullR.getWidth() * 0.35f);
        r = fullR.removeFromLeft (toggleW);
    }
    // Minimoog: вертикальный чёрный переключатель; при ON — зелёный кончик/индикатор
    g.setColour (juce::Colour (toggleBodyVal));
    g.fillRoundedRectangle (r, corner);
    g.setColour (juce::Colour (panelBorderVal));
    g.drawRoundedRectangle (r, corner, 0.8f);
    bool on = button.getToggleState();
    juce::Colour tipCol = on ? juce::Colour (toggleOnVal) : juce::Colour (toggleOffVal);
    float margin = juce::jmin (r.getWidth(), r.getHeight()) * 0.2f;
    auto tipRect = r.reduced (margin);
    if (tipRect.getWidth() > 2 && tipRect.getHeight() > 2)
    {
        g.setColour (tipCol);
        g.fillRoundedRectangle (tipRect, corner - 1.0f);
    }
    if (hasText && fullR.getWidth() > 4)
    {
        g.setColour (button.findColour (juce::ToggleButton::textColourId));
        g.setFont (juce::Font (juce::FontOptions().withHeight (juce::jmin (12.0f, fullR.getHeight() - 2.0f))));
        g.drawText (button.getButtonText(), fullR.reduced (2.0f), juce::Justification::centredLeft, true);
    }
}

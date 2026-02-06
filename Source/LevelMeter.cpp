/*
  ==============================================================================

    LevelMeter.cpp
    Created: 5 Feb 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "LevelMeter.h"
#include <cmath>

//==============================================================================
LevelMeter::LevelMeter()
{
    startTimerHz (30);
}

float LevelMeter::linearToDb (float linear)
{
    if (linear <= 0.0001f)
        return kMinDb;
    float db = 20.0f * std::log10 (linear);
    return juce::jlimit (kMinDb, kMaxDb, db);
}

juce::Colour LevelMeter::getMeterColour (float db) const
{
    if (db >= 0.0f)
        return juce::Colour (0xff8b0000);  // Dark red (over)
    if (db >= -3.0f)
        return juce::Colour (0xffcc6600);  // Orange/yellow (near 0)
    return juce::Colour (0xff20a030);      // Green (safe)
}

void LevelMeter::setLevels (float l, float r)
{
    levelL = juce::jlimit (0.0f, 2.0f, l);
    levelR = juce::jlimit (0.0f, 2.0f, r);
}

void LevelMeter::setPeakHold (float l, float r)
{
    peakHoldL = juce::jlimit (0.0f, 2.0f, l);
    peakHoldR = juce::jlimit (0.0f, 2.0f, r);
}

void LevelMeter::timerCallback()
{
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2);

    const juce::Colour panelFill   { 0xff1a1c20 };
    const juce::Colour panelBorder { 0xff121418 };
    const juce::Colour textColour  { 0xffe0e0e0 };
    const juce::Colour overBg      { 0xff4a1515 };
    const juce::Colour peakBg      { 0xff1a2a4a };
    const juce::Colour truePeakBg  { 0xff1a3a3a };

    g.setColour (panelFill.darker (0.2f));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (panelBorder);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    float dbL = linearToDb (levelL);
    float peakDbL = linearToDb (peakHoldL);

    // Top section: Over, True Peak, Peak readouts
    const int readoutH = 16;
    auto topRow = r.removeFromTop (static_cast<float> (readoutH * 3 + 4));
    g.setFont (juce::Font (juce::FontOptions().withHeight (8.0f)));

    float colW = r.getWidth() * 0.35f;

    // Over
    auto overRow = topRow.removeFromTop (static_cast<float> (readoutH));
    g.setColour (textColour);
    g.drawText ("Over", overRow.removeFromLeft (colW), juce::Justification::centredLeft, true);
    auto overVal = overRow.withWidth (juce::jmin (32.0f, overRow.getWidth() - 4)).reduced (1);
    g.setColour (overBg);
    g.fillRoundedRectangle (overVal, 2.0f);
    g.setColour (textColour);
    g.drawText (juce::String (overloadCount), overVal, juce::Justification::centred, true);

    // True Peak (peak hold L)
    auto trueRow = topRow.removeFromTop (static_cast<float> (readoutH));
    g.setColour (juce::Colours::cornflowerblue);
    g.drawText ("True", trueRow.removeFromLeft (colW), juce::Justification::centredLeft, true);
    auto trueVal = trueRow.withWidth (juce::jmin (40.0f, trueRow.getWidth() - 4)).reduced (1);
    g.setColour (truePeakBg);
    g.fillRoundedRectangle (trueVal, 2.0f);
    g.setColour (textColour);
    juce::String trueStr = (peakDbL > kMinDb + 1) ? juce::String (peakDbL, 1) : "-inf";
    g.drawText (trueStr, trueVal, juce::Justification::centred, true);

    // Peak (instant L)
    auto peakRow = topRow.removeFromTop (static_cast<float> (readoutH));
    g.setColour (juce::Colour (0xffcc6666));
    g.drawText ("Peak", peakRow.removeFromLeft (colW), juce::Justification::centredLeft, true);
    auto peakVal = peakRow.withWidth (juce::jmin (40.0f, peakRow.getWidth() - 4)).reduced (1);
    g.setColour (peakBg);
    g.fillRoundedRectangle (peakVal, 2.0f);
    g.setColour (textColour);
    juce::String peakStr = (dbL > kMinDb + 1) ? juce::String (dbL, 1) : "-inf";
    g.drawText (peakStr, peakVal, juce::Justification::centred, true);

    topRow.removeFromTop (4);

    // dB scale labels (left)
    const float scaleH = r.getHeight();
    const float dbRange = kMaxDb - kMinDb;
    g.setFont (juce::Font (juce::FontOptions().withHeight (8.0f)));
    g.setColour (textColour.withAlpha (0.8f));
    for (float db = kMaxDb; db >= kMinDb; db -= (db >= -20 ? 4 : (db >= -40 ? 10 : 20)))
    {
        float y = r.getY() + (kMaxDb - db) / dbRange * scaleH;
        g.drawText (juce::String (static_cast<int> (db)), r.getX(), y - 6, 18, 12, juce::Justification::centredRight, true);
    }

    // Meter bars area
    auto meterArea = r.withTrimmedLeft (22).reduced (4, 0);
    const float barGap = 4;
    float barW = (meterArea.getWidth() - barGap) / 2.0f;
    auto barL = meterArea.removeFromLeft (barW);
    meterArea.removeFromLeft (barGap);
    auto barR = meterArea;

    auto drawBar = [this, &g, &panelFill, &dbRange] (juce::Rectangle<float> bar, float level, float peakLev)
    {
        g.setColour (panelFill.darker (0.4f));
        g.fillRoundedRectangle (bar, 2.0f);

        float db = linearToDb (level);
        float innerH = bar.getHeight() - 4;
        float barBottom = bar.getBottom() - 2;

        const int segments = 32;
        float segH = innerH / static_cast<float> (segments);
        for (int i = 0; i < segments; ++i)
        {
            float dbSeg = kMinDb + (static_cast<float> (i) / (segments - 1)) * dbRange;
            if (db >= dbSeg - dbRange / segments * 0.5f)
            {
                g.setColour (getMeterColour (dbSeg));
                float segY = barBottom - (i + 1) * segH;
                juce::Rectangle<float> seg (bar.getX() + 2, segY, bar.getWidth() - 4, segH + 0.5f);
                g.fillRoundedRectangle (seg, 1.0f);
            }
        }

        if (peakLev > 0.0001f)
        {
            float peakDb = linearToDb (peakLev);
            float peakNorm = (peakDb - kMinDb) / dbRange;
            peakNorm = juce::jlimit (0.0f, 1.0f, peakNorm);
            float peakY = barBottom - peakNorm * innerH;
            g.setColour (juce::Colour (0xffff3333));
            g.fillRect (bar.getX() + 1, peakY - 0.5f, bar.getWidth() - 2, 1.0f);
        }
    };

    drawBar (barL, levelL, peakHoldL);
    drawBar (barR, levelR, peakHoldR);

    // Scale labels on right
    g.setColour (textColour.withAlpha (0.6f));
    g.drawText ("dB", barR.getRight() + 2, r.getBottom() - 14, 20, 12, juce::Justification::centredLeft, true);

    // Bottom: stereo balance
    r = getLocalBounds().toFloat().reduced (2);
    auto bottomBar = juce::Rectangle<float> (r.getX(), r.getBottom() - 20, r.getWidth(), 18);
    g.setColour (panelFill.darker (0.3f));
    g.fillRoundedRectangle (bottomBar, 3.0f);

    // R на своём месте справа, L рядом с R (слева от R)
    auto rightLabels = bottomBar.removeFromRight (28);
    g.setColour (juce::Colour (0xff4a6aa0));
    g.drawText ("L", rightLabels.removeFromLeft (14), juce::Justification::centred, true);
    g.setColour (juce::Colour (0xff8a3a3a));
    g.drawText ("R", rightLabels, juce::Justification::centred, true);
}

/*
  ==============================================================================

    PluginEditor.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    juce::Font fontHeight (float h) { return juce::Font (juce::FontOptions().withHeight (h)); }

    // Референсный размер окна для масштабирования (пропорции сохраняются при изменении окна)
    const int kRefWidth  = 1200;
    const int kRefHeight = 700;

    // Ширина зоны слева от клавиатуры под Pitch Bend и Mod Wheel (Minimoog style)
    // RANGE (38) + BEND (35) + MOD (35) = 108; клавиатура уже на 38 px
    const int kWheelsAreaWidth = 108;
    const int kWheelRangeColW = 38;
    const int kWheelBendColW = 35;
    const int kWheelModColW = 35;

    /** Масштаб по меньшей стороне, не меньше 0.5 и не больше 2.0 */
    inline float layoutScale (int w, int h)
    {
        float scaleW = static_cast<float> (w) / static_cast<float> (kRefWidth);
        float scaleH = static_cast<float> (h) / static_cast<float> (kRefHeight);
        return juce::jlimit (0.5f, 2.0f, juce::jmin (scaleW, scaleH));
    }

    /** Масштабируемые константы layout (от ref-размера) */
    int sectionHeaderHeight (float scale) { return juce::jmax (18, static_cast<int> (25.0f * scale)); }
    int blockSpacingPx      (float scale) { return juce::jmax (8,  static_cast<int> (15.0f * scale)); }
    int minControlSize      (float scale) { return juce::jmax (24, static_cast<int> (36.0f * scale)); }

    void placeSectionHeader (juce::Rectangle<int>& area, juce::Label& label, int headerH)
    {
        label.setBounds (area.removeFromTop (headerH).reduced (5, 0));
    }

    /** Размер ручки (rotary) — единый для всех секций, как у MOD MIX. */
    static constexpr int kStandardKnobSize = 52;

    /** Один слот: лейбл сверху, контроль в остатке; всё строго внутри rect. */
    void placeSlot (juce::Rectangle<int> slot, juce::Label& lbl, juce::Component& ctrl, int maxLblH)
    {
        if (slot.getWidth() <= 0 || slot.getHeight() <= 0) return;
        int lh = juce::jmin (maxLblH, slot.getHeight() / 4);
        lbl.setBounds (slot.removeFromTop (lh));
        auto ctrlArea = slot.reduced (3);
        if (ctrlArea.getWidth() > 0 && ctrlArea.getHeight() > 0)
            ctrl.setBounds (ctrlArea);
    }

    /** Слот для ручки (rotary): лейбл сверху, ручка — квадрат kStandardKnobSize, по центру (как MOD MIX). */
    void placeKnobSlot (juce::Rectangle<int> slot, juce::Label& lbl, juce::Component& ctrl, int maxLblH)
    {
        if (slot.getWidth() <= 0 || slot.getHeight() <= 0) return;
        int lh = juce::jmin (maxLblH, slot.getHeight() / 4);
        lbl.setBounds (slot.removeFromTop (lh));
        int knobSize = juce::jmin (kStandardKnobSize, slot.getWidth() - 6, juce::jmax (0, slot.getHeight() - 6));
        if (knobSize <= 0) return;
        int x = slot.getX() + (slot.getWidth() - knobSize) / 2;
        int y = slot.getY() + (slot.getHeight() - knobSize) / 2;
        ctrl.setBounds (x, y, knobSize, knobSize);
    }

    // Палитра в стиле Minimoog: тёмная панель, кремовые подписи, «дерево» по бокам
    const juce::Colour chassisDark    { 0xff0f1012 };   // почти чёрный корпус
    const juce::Colour chassisMid     { 0xff16181a };
    const juce::Colour panelFill     { 0xff1a1c20 };   // тёмная панель Minimoog
    const juce::Colour panelBorder   { 0xff121418 };
    const juce::Colour panelHighlight{ 0xff2a2e34 };
    const juce::Colour metalStrip    { 0xff242830 };
    const juce::Colour metalHighlight{ 0xff363a42 };
    const juce::Colour screwColour   { 0xff454a54 };
    const juce::Colour screwInner    { 0xff303438 };
    // Деревянные боковины Minimoog (орех)
    const juce::Colour woodDark      { 0xff3d2a1a };
    const juce::Colour woodMid       { 0xff5c4028 };
    const juce::Colour woodLight     { 0xff7a5a38 };
    
    void drawHardwarePanel (juce::Graphics& g, juce::Rectangle<float> r, float cornerRadius = 6.0f)
    {
        g.setColour (panelFill);
        g.fillRoundedRectangle (r, cornerRadius);
        g.setColour (panelBorder);
        g.drawRoundedRectangle (r, cornerRadius, 1.2f);
        // Лёгкий блик по верхнему краю
        g.setColour (panelHighlight.withAlpha (0.4f));
        g.drawHorizontalLine (r.getY() + 1, r.getX() + 2, r.getRight() - 2);
        // «Винты» по углам
        const float screwR = 3.0f;
        g.setColour (screwColour);
        for (float x : { r.getX() + 8, r.getRight() - 8 })
            for (float y : { r.getY() + 8, r.getBottom() - 8 })
                g.fillEllipse (x - screwR, y - screwR, screwR * 2, screwR * 2);
        g.setColour (screwInner);
        const float innerR = 1.2f;
        for (float x : { r.getX() + 8, r.getRight() - 8 })
            for (float y : { r.getY() + 8, r.getBottom() - 8 })
                g.fillEllipse (x - innerR, y - innerR, innerR * 2, innerR * 2);
    }
    
    void drawTitleBar (juce::Graphics& g, juce::Rectangle<int> area)
    {
        auto r = area.toFloat();
        juce::ColourGradient grad (metalHighlight, r.getX(), r.getY(),
                                   metalStrip, r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (r);
        g.setColour (panelBorder);
        g.drawHorizontalLine (0, 0.0f, static_cast<float> (area.getWidth()));
        g.drawHorizontalLine (area.getHeight() - 1, 0.0f, static_cast<float> (area.getWidth()));
    }
}

//==============================================================================
ModularSynthAudioProcessorEditor::ModularSynthAudioProcessorEditor (ModularSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Set editor size (small default size)
    setSize (1200, 700);
    
    // Окно масштабируемое; полноэкран — через зелёную кнопку в заголовке (рядом со свернуть/закрыть)
    setResizable (true, true);
    setResizeLimits (1200, 700, 10000, 10000);  // Minimum size, no maximum

    // Единый LookAndFeel под «железо» — кастомные крутилки и фейдеры
    hardwareLookAndFeel = std::make_unique<HardwareLookAndFeel>();
    setLookAndFeel (hardwareLookAndFeel.get());
    
    // Oscillator section - Waveform Selector (Nord Stage style with LED indicators)
    waveformSelector.onWaveformChanged = [this] (int index) {
        auto* param = audioProcessor.getValueTreeState().getParameter ("waveform");
        if (param != nullptr)
            param->setValueNotifyingHost (static_cast<float> (juce::jlimit (0, 4, index)) / 4.0f);  // 5 choices
    };
    addAndMakeVisible (waveformSelector);
    
    // Initialize waveform selector from parameter value
    {
        auto* param = audioProcessor.getValueTreeState().getParameter ("waveform");
        if (param != nullptr)
        {
            int currentValue = static_cast<int> (std::round (param->getValue() * 4.0));  // 5 choices: 0–4
            waveformSelector.setSelectedWaveform (juce::jlimit (0, 4, currentValue));
        }
    }
    
    waveformLabel.setText ("OSC 1", juce::dontSendNotification);
    waveformLabel.setJustificationType (juce::Justification::centred);
    waveformLabel.setFont (fontHeight (11.0f));
    addAndMakeVisible (waveformLabel);
    
    // Oscillator 2 section
    waveform2Selector.onWaveformChanged = [this] (int index) {
        auto* param = audioProcessor.getValueTreeState().getParameter ("waveform2");
        if (param != nullptr)
            param->setValueNotifyingHost (static_cast<float> (juce::jlimit (0, 4, index)) / 4.0f);  // 5 choices
    };
    addAndMakeVisible (waveform2Selector);
    
    // Initialize waveform2 selector from parameter value
    {
        auto* param = audioProcessor.getValueTreeState().getParameter ("waveform2");
        if (param != nullptr)
        {
            int currentValue = static_cast<int> (std::round (param->getValue() * 4.0));  // 5 choices
            waveform2Selector.setSelectedWaveform (juce::jlimit (0, 4, currentValue));
        }
    }
    
    waveform2Label.setText ("OSC 2", juce::dontSendNotification);
    waveform2Label.setJustificationType (juce::Justification::centred);
    waveform2Label.setFont (fontHeight (11.0f));
    addAndMakeVisible (waveform2Label);
    
    // Oscillator 3 (Minimoog-style third VCO)
    waveform3Selector.onWaveformChanged = [this] (int index) {
        auto* param = audioProcessor.getValueTreeState().getParameter ("waveform3");
        if (param != nullptr)
            param->setValueNotifyingHost (static_cast<float> (juce::jlimit (0, 4, index)) / 4.0f);  // 5 choices
    };
    addAndMakeVisible (waveform3Selector);
    {
        auto* param = audioProcessor.getValueTreeState().getParameter ("waveform3");
        if (param != nullptr)
        {
            int currentValue = static_cast<int> (std::round (param->getValue() * 4.0));  // 5 choices
            waveform3Selector.setSelectedWaveform (juce::jlimit (0, 4, currentValue));
        }
    }
    waveform3Label.setText ("OSC 3", juce::dontSendNotification);
    waveform3Label.setJustificationType (juce::Justification::centred);
    waveform3Label.setFont (fontHeight (11.0f));
    addAndMakeVisible (waveform3Label);
    
    // RANGE (Minimoog 32′–2′): регуляторы-переключатели 0–4 для каждого осциллятора
    auto setupRangeKnob = [this] (juce::Slider& slider, juce::Label& label, const juce::String& paramId)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange (0.0, 4.0, 1.0);  // 5 позиций: 32′, 16′, 8′, 4′, 2′
        slider.setValue (1.0);  // 16′ по умолчанию
        slider.setSliderSnapsToMousePosition (false);
        slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4a90e2));
        slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
        slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe0e0e0));
        slider.setPopupDisplayEnabled (true, false, this, 20);
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.textFromValueFunction = [] (double v) {
            int i = juce::jlimit (0, 4, static_cast<int> (std::round (v)));
            switch (i)
            {
                case 0: return juce::String ("32′");
                case 1: return juce::String ("16′");
                case 2: return juce::String ("8′");
                case 3: return juce::String ("4′");
                default: return juce::String ("2′");
            }
        };
        slider.setTooltip ("Range (organ footage, Minimoog style)");
        addAndMakeVisible (slider);
        label.setText ("RANGE", juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (fontHeight (9.0f));
        label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible (label);
        slider.onValueChange = [this, &slider, paramId] {
            auto* p = audioProcessor.getValueTreeState().getParameter (paramId);
            if (p != nullptr)
                p->setValueNotifyingHost (static_cast<float> (slider.getValue() / 4.0));
        };
    };
    setupRangeKnob (osc1RangeSlider, osc1RangeLabel, "osc1Footage");
    setupRangeKnob (osc2RangeSlider, osc2RangeLabel, "osc2Footage");
    setupRangeKnob (osc3RangeSlider, osc3RangeLabel, "osc3Footage");
    
    // Setup all sliders as knobs (rotary style); 4th arg = tooltip (name + range/unit)
    auto setupKnob = [this] (juce::Slider& slider, juce::Label& label, const juce::String& labelText,
                              const juce::String& tooltip = juce::String())
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4a90e2));
        slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
        slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe0e0e0));
        if (tooltip.isNotEmpty())
            slider.setTooltip (tooltip);
        slider.setPopupDisplayEnabled (true, false, this, 20);
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        addAndMakeVisible (slider);
        
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (fontHeight (9.0f));
        label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible (label);
    };
    
    // Osc 1 SYNC (toggle: phase reset on note-on when on)
    osc1SyncLabel.setText ("SYNC", juce::dontSendNotification);
    osc1SyncLabel.setJustificationType (juce::Justification::centred);
    osc1SyncLabel.setFont (fontHeight (9.0f));
    osc1SyncLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (osc1SyncLabel);
    osc1SyncToggle.setButtonText ("");
    osc1SyncToggle.setTooltip ("Osc 1 Sync: when on, reset oscillator phase on each note-on");
    addAndMakeVisible (osc1SyncToggle);
    
    // Oscillator 2 Mix Knob
    setupKnob (osc2MixSlider, osc2MixLabel, "MIX", "Osc 2 mix (0–10)");
    osc2MixSlider.setRange (0.0, 1.0, 0.01);
    osc2MixSlider.setValue (0.0);
    
    // Oscillator 2 Detune Knob
    setupKnob (osc2DetuneSlider, osc2DetuneLabel, "FREQUENCY", "Frequency (±7 semitones, Minimoog style)");
    osc2DetuneSlider.setRange (-12.0, 12.0, 0.1);
    osc2DetuneSlider.setValue (0.0);
    
    // Oscillator 3 (Minimoog-style third VCO) Mix и Detune
    setupKnob (osc3MixSlider, osc3MixLabel, "MIX", "Osc 3 mix (0–1)");
    osc3MixSlider.setRange (0.0, 1.0, 0.01);
    osc3MixSlider.setValue (0.0);
    setupKnob (osc3DetuneSlider, osc3DetuneLabel, "FREQUENCY", "Osc 3 detune (±7 semitones)");
    osc3DetuneSlider.setRange (-12.0, 12.0, 0.1);
    osc3DetuneSlider.setValue (0.0);
    
    // CONTROLLERS (Minimoog): TUNE — высота первого осциллятора
    setupKnob (tuneSlider, tuneLabel, "TUNE", "Oscillator 1 pitch (±12 semitones)");
    tuneSlider.setRange (-12.0, 12.0, 0.1);
    tuneSlider.setValue (0.0);
    tuneSlider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " st"; };
    
    setupKnob (glideTimeSlider, glideTimeLabel, "GLIDE", "Portamento / Glide (0=off, ms)");
    glideTimeSlider.setRange (0.0, 2000.0, 0.5);
    glideTimeSlider.setMouseDragSensitivity (450);
    glideTimeSlider.setSliderSnapsToMousePosition (false);  // Без перескока при первом касании от 0
    glideTimeSlider.setValue (0.0);
    glideTimeSlider.textFromValueFunction = [] (double v) { return v < 1 ? "off" : juce::String (v, (v >= 10.0 ? 0 : 1)) + " ms"; };
    
    setupKnob (modMixSlider, modMixLabel, "MOD MIX", "Mod Wheel intensity (active with Osc Mod or Filter Mod)");
    modMixSlider.setRange (0.0, 1.0, 0.01);
    modMixSlider.setValue (0.5);
    
    oscModToggle.setButtonText ("OSC MOD");
    oscModToggle.setTooltip ("Oscillator Modulation: route Mod Wheel to pitch");
    addAndMakeVisible (oscModToggle);
    oscModLabel.setText ("Osc Mod", juce::dontSendNotification);
    oscModLabel.setJustificationType (juce::Justification::centred);
    oscModLabel.setFont (fontHeight (9.0f));
    oscModLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (oscModLabel);
    
    filterModToggle.setButtonText ("FILTER MOD");
    filterModToggle.setTooltip ("Filter Modulation: route Mod Wheel to filter cutoff");
    addAndMakeVisible (filterModToggle);
    filterModLabel.setText ("Filt Mod", juce::dontSendNotification);
    filterModLabel.setJustificationType (juce::Justification::centred);
    filterModLabel.setFont (fontHeight (9.0f));
    filterModLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (filterModLabel);
    
    setupKnob (subOscMixSlider, subOscMixLabel, "NOISE", "Noise / Sub oscillator (0–10)");
    subOscMixSlider.setRange (0.0, 1.0, 0.01);
    subOscMixSlider.setValue (0.0);
    
    // Amplitude Knob
    setupKnob (amplitudeSlider, amplitudeLabel, "VOL", "Volume (0–10, main level)");
    amplitudeSlider.setRange (0.0, 1.0, 0.01);
    amplitudeSlider.setValue (0.7);
    
    // ADSR Sliders (knob style - rotary); 4th arg = tooltip
    auto setupSlider = [this] (juce::Slider& slider, juce::Label& label, const juce::String& labelText,
                               const juce::String& tooltip = juce::String())
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4a90e2));
        slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
        slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe0e0e0));
        if (tooltip.isNotEmpty())
            slider.setTooltip (tooltip);
        slider.setPopupDisplayEnabled (true, false, this, 20);
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        addAndMakeVisible (slider);
        
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (fontHeight (9.0f));
        label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible (label);
    };
    
    // ADSR Envelope section (Nord Stage 3 style: 0-10 seconds)
    setupSlider (attackSlider, attackLabel, "ATTACK", "Attack time (10 ms – 10 s)");
    attackSlider.setRange (0.0, 10.0, 0.01);
    attackSlider.setValue (0.0);
    attackSlider.textFromValueFunction = [](double value) { 
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s"; 
    };
    
    setupSlider (decaySlider, decayLabel, "DECAY", "Decay time (10 ms – 10 s)");
    decaySlider.setRange (0.0, 10.0, 0.01);
    decaySlider.setValue (0.5);
    decaySlider.textFromValueFunction = [](double value) { 
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s"; 
    };
    
    // Sustain: same style as other knobs (no value display under knob)
    setupSlider (sustainSlider, sustainLabel, "SUSTAIN", "Sustain level (0–100%)");
    sustainSlider.setRange (0.0, 100.0, 0.1);
    sustainSlider.setValue (50.0);  // Default: 50%
    
    // Filter section: CUTOFF, Emphasis (resonance), CONTOUR
    setupSlider (filterCutoffSlider, filterCutoffLabel, "CUTOFF", "Cutoff frequency (-6…+6 / 0–127)");
    filterCutoffSlider.setRange (0.0, 127.0, 0.1);
    filterCutoffSlider.setValue (64.0);
    
    setupSlider (filterResonanceSlider, filterResonanceLabel, "EMPHASIS", "Emphasis / Resonance (0–10)");
    filterResonanceSlider.setRange (0.0, 10.0, 0.01);
    filterResonanceSlider.setValue (0.5);
    
    setupSlider (adsrToFilterSlider, adsrToFilterLabel, "CONTOUR", "Amount of contour → filter (0–10)");
    adsrToFilterSlider.setRange (0.0, 1.0, 0.01);
    adsrToFilterSlider.setValue (0.0);
    
    // LOUDNESS COUNTER: Attack Time, Decay Time, Sustain level (same params as FILTER envelope)
    setupSlider (loudnessAttackSlider, loudnessAttackLabel, "ATTACK", "Attack time (10 ms – 10 s)");
    loudnessAttackSlider.setRange (0.0, 10.0, 0.01);
    loudnessAttackSlider.setValue (0.0);
    loudnessAttackSlider.textFromValueFunction = [](double value) {
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s";
    };
    setupSlider (loudnessDecaySlider, loudnessDecayLabel, "DECAY", "Decay time (10 ms – 10 s)");
    loudnessDecaySlider.setRange (0.0, 10.0, 0.01);
    loudnessDecaySlider.setValue (0.5);
    loudnessDecaySlider.textFromValueFunction = [](double value) {
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s";
    };
    setupSlider (loudnessSustainSlider, loudnessSustainLabel, "SUSTAIN", "Sustain level (0–100%)");
    loudnessSustainSlider.setRange (0.0, 100.0, 0.1);
    loudnessSustainSlider.setValue (50.0);
    
    // Attach parameters (thread-safe connection)
    // Waveform selectors are handled via callbacks, no attachment needed
    
    osc2MixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "osc2Mix", osc2MixSlider);
    
    osc2DetuneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "osc2Detune", osc2DetuneSlider);
    osc1SyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "osc1Sync", osc1SyncToggle);
    osc3MixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "osc3Mix", osc3MixSlider);
    osc3DetuneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "osc3Detune", osc3DetuneSlider);
    
    tuneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "tune", tuneSlider);
    glideTimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "glideTime", glideTimeSlider);
    modMixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "modMix", modMixSlider);
    oscModToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "oscModToggle", oscModToggle);
    filterModToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "filterModToggle", filterModToggle);
    
    subOscMixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "subOscMix", subOscMixSlider);
    
    amplitudeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "amplitude", amplitudeSlider);
    
    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "attack", attackSlider);
    
    decayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "decay", decaySlider);
    
    sustainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "sustain", sustainSlider);
    
    filterCutoffAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "filterCutoff", filterCutoffSlider);
    filterResonanceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "filterResonance", filterResonanceSlider);
    adsrToFilterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "adsrToFilter", adsrToFilterSlider);
    loudnessAttackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "attack", loudnessAttackSlider);
    loudnessDecayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "decay", loudnessDecaySlider);
    loudnessSustainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "sustain", loudnessSustainSlider);
    
    // Output section: VOLUME (rotary, 0–10), UNISON, A-440, VOICE DETUNE, POLYPHONIC
    setupKnob (masterVolumeSlider, masterVolumeLabel, "VOLUME", "Output level (0–10)");
    masterVolumeSlider.setRange (0.0, 10.0, 0.01);
    masterVolumeSlider.setValue (7.0);
    masterVolumeSlider.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    
    unisonLabel.setText ("UNISON", juce::dontSendNotification);
    unisonLabel.setJustificationType (juce::Justification::centred);
    unisonLabel.setFont (fontHeight (9.0f));
    unisonLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (unisonLabel);
    unisonToggle.setButtonText ("");
    unisonToggle.setTooltip ("Unison: stack multiple voices per note with detune");
    addAndMakeVisible (unisonToggle);
    
    a440Label.setText ("A-440", juce::dontSendNotification);
    a440Label.setJustificationType (juce::Justification::centred);
    a440Label.setFont (fontHeight (9.0f));
    a440Label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (a440Label);
    a440Button.setComponentID ("a440");
    a440Button.setButtonText ("A-440");
    a440Button.setTooltip ("Play reference tone A4 (440 Hz)");
    a440Button.onClick = [this] {
        audioProcessor.getMidiKeyboardState().noteOn (0, 69, 1.0f);  // A4
        juce::Timer::callAfterDelay (800, [this] {
            audioProcessor.getMidiKeyboardState().noteOff (0, 69, 1.0f);
        });
    };
    addAndMakeVisible (a440Button);
    
    setupKnob (voiceDetuneSlider, voiceDetuneLabel, "VOICE DETUNE", "Unison detune amount (0–50 cents)");
    voiceDetuneSlider.setRange (0.0, 50.0, 0.1);
    voiceDetuneSlider.setValue (5.0);
    voiceDetuneSlider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " ct"; };
    
    polyphonicLabel.setText ("POLYPHONIC", juce::dontSendNotification);
    polyphonicLabel.setJustificationType (juce::Justification::centred);
    polyphonicLabel.setFont (fontHeight (9.0f));
    polyphonicLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (polyphonicLabel);
    polyphonicToggle.setButtonText ("");
    polyphonicToggle.setTooltip ("Polyphonic: multiple notes; off = mono (one note at a time)");
    addAndMakeVisible (polyphonicToggle);
    
    outputSectionLabel.setText ("OUTPUT", juce::dontSendNotification);
    outputSectionLabel.setJustificationType (juce::Justification::centred);
    outputSectionLabel.setFont (fontHeight (12.0f));
    outputSectionLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (outputSectionLabel);

    // Pitch Bend и Mod Wheel (Minimoog-style, слева от клавиатуры)
    auto setupWheel = [this] (juce::Slider& slider, juce::Label& label, const juce::String& labelText,
                              double minVal, double maxVal, double defaultVal, const juce::String& tooltip)
    {
        slider.setSliderStyle (juce::Slider::LinearVertical);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange (minVal, maxVal, (maxVal - minVal) > 2.0 ? 0.01 : 0.001);
        slider.setValue (defaultVal);
        slider.setPopupDisplayEnabled (true, false, this, 20);
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour (juce::Slider::trackColourId, juce::Colour (0xff4a90e2));
        slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe0e0e0));
        slider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff2a2a2a));
        slider.setTooltip (tooltip);
        addAndMakeVisible (slider);
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (fontHeight (9.0f));
        label.setColour (juce::Label::textColourId, juce::Colour (0xffe8e0d0));
        addAndMakeVisible (label);
    };
    // RANGE: сила изменения высоты колеса BEND (2–24 полутонов), маленькая ручка рядом с BEND
    setupKnob (pitchBendRangeSlider, pitchBendRangeLabel, "RANGE", "Pitch Bend range (2–24 semitones)");
    pitchBendRangeSlider.setRange (2.0, 24.0, 0.5);
    pitchBendRangeSlider.setValue (2.0);
    pitchBendRangeSlider.textFromValueFunction = [] (double v) { return juce::String (static_cast<int> (v)) + " st"; };
    
    setupWheel (pitchBendSlider, pitchBendLabel, "BEND", -1.0, 1.0, 0.0, "Pitch Bend (range 2–24 semitones)");
    pitchBendSlider.setComponentID ("pitchWheel");
    pitchBendSlider.onDragEnd = [this] {
        pitchBendSlider.setValue (0.0, juce::sendNotificationSync);
    };
    setupWheel (modWheelSlider, modWheelLabel, "MOD", 0.0, 1.0, 0.0, "Mod Wheel: modulates pitch (Osc Mod) or filter (Filter Mod) when toggles + MOD MIX");
    modWheelSlider.setComponentID ("modWheel");
    
    // Банк пресетов: отдельный блок «PRESET» в левой колонке (над EFFECT 1)
    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType (juce::Justification::centred);
    presetLabel.setFont (fontHeight (12.0f));
    presetLabel.setColour (juce::Label::textColourId, juce::Colour (0xff90e24a));
    addAndMakeVisible (presetLabel);
    presetComboBox.addItem ("Init", 1);
    presetComboBox.addItem ("Bass", 2);
    presetComboBox.addItem ("Lead", 3);
    presetComboBox.addItem ("Pad", 4);
    presetComboBox.setSelectedId (audioProcessor.getCurrentProgramIndex() + 1, juce::dontSendNotification);
    presetComboBox.onChange = [this] {
        int idx = presetComboBox.getSelectedId() - 1;
        if (idx >= 0 && idx <= 3)
            audioProcessor.setCurrentProgram (idx);
    };
    presetComboBox.setTooltip ("Preset: Init / Bass / Lead / Pad");
    addAndMakeVisible (presetComboBox);
    
    savePresetButton.setButtonText ("");
    savePresetButton.setComponentID ("savePreset");
    savePresetButton.setTooltip ("Save current sound to .modularpreset file");
    savePresetButton.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser> ("Save preset",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
            "*.modularpreset");
        auto* fc = fileChooser.get();
        fc->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
            [this, fc] (const juce::FileChooser& chooser)
            {
                juce::File f = chooser.getResult();
                if (f == juce::File())
                    { if (fileChooser.get() == fc) fileChooser.reset(); return; }
                if (f.getFileExtension().isEmpty())
                    f = f.withFileExtension ("modularpreset");
                juce::MemoryBlock block;
                audioProcessor.getStateInformation (block);
                if (f.replaceWithData (block.getData(), block.getSize()))
                {
                    juce::Component::SafePointer<ModularSynthAudioProcessorEditor> sp (this);
                    juce::Timer::callAfterDelay (400, [sp] { if (sp != nullptr) sp->savePresetButton.repaint(); });
                }
                if (fileChooser.get() == fc)
                    fileChooser.reset();
            });
    };
    addAndMakeVisible (savePresetButton);

    loadPresetButton.setButtonText ("");
    loadPresetButton.setComponentID ("loadPreset");
    loadPresetButton.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser> ("Load preset",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
            "*.modularpreset");
        auto* fc = fileChooser.get();
        fc->launchAsync (juce::FileBrowserComponent::openMode,
            [this, fc] (const juce::FileChooser& chooser)
            {
                juce::File f = chooser.getResult();
                if (f.existsAsFile())
                {
                    juce::MemoryBlock block;
                    if (f.loadFileAsData (block))
                        audioProcessor.setStateInformation (block.getData(), static_cast<int> (block.getSize()));
                }
                if (fileChooser.get() == fc)
                    fileChooser.reset();
            });
    };
    loadPresetButton.setTooltip ("Load preset from .modularpreset file");
    addAndMakeVisible (loadPresetButton);
    
    // Section title labels
    // Minimoog-style: MODIFIER = VCF (filter) + VCA (amplifier/contour)
    synthSectionLabel.setText ("MODIFIER (VCF / VCA)", juce::dontSendNotification);
    synthSectionLabel.setJustificationType (juce::Justification::centred);
    synthSectionLabel.setFont (fontHeight (12.0f));
    synthSectionLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (synthSectionLabel);
    
    filterBlockLabel.setText ("FILTER", juce::dontSendNotification);
    filterBlockLabel.setJustificationType (juce::Justification::centred);
    filterBlockLabel.setFont (fontHeight (11.0f));
    filterBlockLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (filterBlockLabel);
    
    loudnessBlockLabel.setText ("LOUDNESS COUNTER", juce::dontSendNotification);
    loudnessBlockLabel.setJustificationType (juce::Justification::centred);
    loudnessBlockLabel.setFont (fontHeight (11.0f));
    loudnessBlockLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (loudnessBlockLabel);
    
    // Блок OSC CONTROL / OSCILLATOR BANK — отдельная панель (как на референсе)
    oscControlSectionLabel.setText ("OSCILLATOR BANK", juce::dontSendNotification);
    oscControlSectionLabel.setJustificationType (juce::Justification::centred);
    oscControlSectionLabel.setFont (fontHeight (12.0f));
    oscControlSectionLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (oscControlSectionLabel);

    osc1RowLabel.setText ("OSCILLATOR - 1", juce::dontSendNotification);
    osc1RowLabel.setJustificationType (juce::Justification::centred);
    osc1RowLabel.setFont (fontHeight (10.0f));
    osc1RowLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (osc1RowLabel);

    osc2RowLabel.setText ("OSCILLATOR - 2", juce::dontSendNotification);
    osc2RowLabel.setJustificationType (juce::Justification::centred);
    osc2RowLabel.setFont (fontHeight (10.0f));
    osc2RowLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (osc2RowLabel);

    osc3RowLabel.setText ("OSCILLATOR - 3", juce::dontSendNotification);
    osc3RowLabel.setJustificationType (juce::Justification::centred);
    osc3RowLabel.setFont (fontHeight (10.0f));
    osc3RowLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (osc3RowLabel);
    
    mixerSectionLabel.setText ("MIXER", juce::dontSendNotification);
    mixerSectionLabel.setJustificationType (juce::Justification::centred);
    mixerSectionLabel.setFont (fontHeight (12.0f));
    mixerSectionLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (mixerSectionLabel);
    
    controllersSectionLabel.setText ("CONTROLLERS", juce::dontSendNotification);
    controllersSectionLabel.setJustificationType (juce::Justification::centred);
    controllersSectionLabel.setFont (fontHeight (12.0f));
    controllersSectionLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (controllersSectionLabel);
    
    pitchBendAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "pitchBend", pitchBendSlider);
    pitchBendRangeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "pitchBendRange", pitchBendRangeSlider);
    modWheelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "modWheel", modWheelSlider);  // Mod Wheel (Minimoog: Osc/Filter Mod)
    
    masterVolumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "masterVolume", masterVolumeSlider);
    unisonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "unison", unisonToggle);
    voiceDetuneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "voiceDetune", voiceDetuneSlider);
    polyphonicAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "polyphonic", polyphonicToggle);
    
    // Arpeggiator controls setup
    arpSectionLabel.setText ("ARPEGGIATOR", juce::dontSendNotification);
    arpSectionLabel.setJustificationType (juce::Justification::centred);
    arpSectionLabel.setFont (fontHeight (12.0f));
    arpSectionLabel.setColour (juce::Label::textColourId, juce::Colour (0xff90e24a));
    addAndMakeVisible (arpSectionLabel);
    
    arpEnabledLabel.setText ("ON", juce::dontSendNotification);
    arpEnabledLabel.setJustificationType (juce::Justification::centred);
    arpEnabledLabel.setFont (fontHeight (9.0f));
    arpEnabledLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpEnabledLabel);
    
    arpEnabledButton.setButtonText ("ARP");
    arpEnabledButton.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    arpEnabledButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4a90e2));
    arpEnabledButton.setTooltip ("Arpeggiator on/off");
    addAndMakeVisible (arpEnabledButton);
    
    arpPatternComboBox.addItem ("Up", 1);
    arpPatternComboBox.addItem ("Down", 2);
    arpPatternComboBox.addItem ("UpDown", 3);
    arpPatternComboBox.addItem ("DownUp", 4);
    arpPatternComboBox.addItem ("Random", 5);
    arpPatternComboBox.addItem ("Chord", 6);
    arpPatternComboBox.setSelectedId (1);
    arpPatternComboBox.setTooltip ("Arpeggio pattern (Up / Down / UpDown / DownUp / Random / Chord)");
    addAndMakeVisible (arpPatternComboBox);
    
    arpPatternLabel.setText ("Pattern", juce::dontSendNotification);
    arpPatternLabel.setJustificationType (juce::Justification::centred);
    arpPatternLabel.setFont (fontHeight (9.0f));
    arpPatternLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpPatternLabel);
    
    setupSlider (arpTempoSlider, arpTempoLabel, "Tempo");
    arpTempoSlider.setRange (20.0, 300.0, 1.0);
    arpTempoSlider.setValue (120.0);
    
    setupSlider (arpGateTimeSlider, arpGateTimeLabel, "Gate");
    arpGateTimeSlider.setRange (0.1, 1.0, 0.01);
    arpGateTimeSlider.setValue (0.5);
    
    setupSlider (arpOctaveRangeSlider, arpOctaveRangeLabel, "Octaves");
    arpOctaveRangeSlider.setRange (1.0, 4.0, 1.0);
    arpOctaveRangeSlider.setValue (1.0);
    
    arpChordTypeComboBox.addItem ("Major", 1);
    arpChordTypeComboBox.addItem ("Minor", 2);
    arpChordTypeComboBox.addItem ("Dim", 3);
    arpChordTypeComboBox.addItem ("Aug", 4);
    arpChordTypeComboBox.addItem ("Sus2", 5);
    arpChordTypeComboBox.addItem ("Sus4", 6);
    arpChordTypeComboBox.addItem ("Maj7", 7);
    arpChordTypeComboBox.addItem ("Min7", 8);
    arpChordTypeComboBox.addItem ("Dom7", 9);
    arpChordTypeComboBox.setSelectedId (1);
    addAndMakeVisible (arpChordTypeComboBox);
    
    arpChordTypeLabel.setText ("Chord", juce::dontSendNotification);
    arpChordTypeLabel.setJustificationType (juce::Justification::centred);
    arpChordTypeLabel.setFont (fontHeight (9.0f));
    arpChordTypeLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpChordTypeLabel);
    
    arpKeyRootComboBox.addItem ("C", 1);
    arpKeyRootComboBox.addItem ("C#", 2);
    arpKeyRootComboBox.addItem ("D", 3);
    arpKeyRootComboBox.addItem ("D#", 4);
    arpKeyRootComboBox.addItem ("E", 5);
    arpKeyRootComboBox.addItem ("F", 6);
    arpKeyRootComboBox.addItem ("F#", 7);
    arpKeyRootComboBox.addItem ("G", 8);
    arpKeyRootComboBox.addItem ("G#", 9);
    arpKeyRootComboBox.addItem ("A", 10);
    arpKeyRootComboBox.addItem ("A#", 11);
    arpKeyRootComboBox.addItem ("B", 12);
    arpKeyRootComboBox.setSelectedId (1);
    addAndMakeVisible (arpKeyRootComboBox);
    
    arpKeyRootLabel.setText ("Key", juce::dontSendNotification);
    arpKeyRootLabel.setJustificationType (juce::Justification::centred);
    arpKeyRootLabel.setFont (fontHeight (9.0f));
    arpKeyRootLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpKeyRootLabel);
    
    // Arpeggiator attachments
    arpEnabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "arpEnabled", arpEnabledButton);
    arpPatternAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getValueTreeState(), "arpPattern", arpPatternComboBox);
    arpTempoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "arpTempo", arpTempoSlider);
    arpGateTimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "arpGateTime", arpGateTimeSlider);
    arpOctaveRangeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "arpOctaveRange", arpOctaveRangeSlider);
    arpChordTypeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getValueTreeState(), "arpChordType", arpChordTypeComboBox);
    // Note: arpKeyRoot is an Int parameter, so we need to handle it differently
    // For now, we'll use a callback approach
    arpKeyRootComboBox.onChange = [this] {
        auto* param = audioProcessor.getValueTreeState().getParameter ("arpKeyRoot");
        if (param != nullptr)
        {
            int selectedId = arpKeyRootComboBox.getSelectedId();
            if (selectedId > 0)
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (selectedId - 1)));
        }
    };
    
    // Setup envelope display
    addAndMakeVisible (envelopeDisplay);
    
    // Update envelope display when ADSR parameters change (release fixed at 0.3s, no UI control)
    const float defaultReleaseForDisplay = 0.3f;
    attackSlider.onValueChange = [this, defaultReleaseForDisplay] {
        envelopeDisplay.setEnvelopeParameters (
            static_cast<float> (attackSlider.getValue()),
            static_cast<float> (decaySlider.getValue()),
            static_cast<float> (sustainSlider.getValue()),
            defaultReleaseForDisplay
        );
    };
    
    decaySlider.onValueChange = [this, defaultReleaseForDisplay] {
        envelopeDisplay.setEnvelopeParameters (
            static_cast<float> (attackSlider.getValue()),
            static_cast<float> (decaySlider.getValue()),
            static_cast<float> (sustainSlider.getValue()),
            defaultReleaseForDisplay
        );
    };
    
    sustainSlider.onValueChange = [this, defaultReleaseForDisplay] {
        envelopeDisplay.setEnvelopeParameters (
            static_cast<float> (attackSlider.getValue()),
            static_cast<float> (decaySlider.getValue()),
            static_cast<float> (sustainSlider.getValue()),
            defaultReleaseForDisplay
        );
    };
    
    // Initial envelope display update
    envelopeDisplay.setEnvelopeParameters (
        static_cast<float> (attackSlider.getValue()),
        static_cast<float> (decaySlider.getValue()),
        static_cast<float> (sustainSlider.getValue()),
        defaultReleaseForDisplay
    );
    
    // Listen for MIDI note on to trigger envelope animation
    audioProcessor.getMidiKeyboardState().addListener (this);
    
    // Start timer for parameter synchronization (update UI when parameters change externally)
    startTimer (50);  // Check every 50ms
    
    // Virtual MIDI keyboard - create and configure
    midiKeyboard = std::make_unique<juce::MidiKeyboardComponent> (audioProcessor.getMidiKeyboardState(),
                                                                    juce::MidiKeyboardComponent::horizontalKeyboard);
    
    // Configure keyboard BEFORE adding to hierarchy
    midiKeyboard->setMidiChannel (1);
    midiKeyboard->setKeyWidth (25.0f);
    midiKeyboard->setScrollButtonsVisible (false);
    midiKeyboard->setAvailableRange (36, 108);
    midiKeyboard->setLowestVisibleKey (60);
    midiKeyboard->setKeyPressBaseOctave (5);
    
    // Make visible and enabled
    midiKeyboard->setVisible (true);
    midiKeyboard->setEnabled (true);
    midiKeyboard->setOpaque (true);
    
    // Add to component hierarchy
    addAndMakeVisible (midiKeyboard.get());
    
    // Trigger initial layout to ensure keyboard is positioned correctly
    resized();
}

ModularSynthAudioProcessorEditor::~ModularSynthAudioProcessorEditor()
{
    setLookAndFeel (nullptr);  // Release before destroying HardwareLookAndFeel
    stopTimer();
    audioProcessor.getMidiKeyboardState().removeListener (this);
}

//==============================================================================
void ModularSynthAudioProcessorEditor::handleNoteOn (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity)
{
    juce::ignoreUnused (source, midiChannel, velocity);
    if (midiNoteNumber >= 0)
    {
        envelopeDisplay.setTriggered (true);
    }
}

void ModularSynthAudioProcessorEditor::handleNoteOff (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity)
{
    juce::ignoreUnused (source, midiChannel, midiNoteNumber, velocity);
    // Envelope will complete naturally
}

//==============================================================================
void ModularSynthAudioProcessorEditor::timerCallback()
{
    // Synchronize waveform selectors with parameter values (in case they change externally, e.g., from preset)
    auto* waveformParam = audioProcessor.getValueTreeState().getParameter ("waveform");
    if (waveformParam != nullptr)
    {
        int currentValue = static_cast<int> (std::round (waveformParam->getValue() * 4.0));  // 5 choices
        if (waveformSelector.getSelectedWaveform() != currentValue)
            waveformSelector.setSelectedWaveform (juce::jlimit (0, 4, currentValue));
    }
    
    auto* waveform2Param = audioProcessor.getValueTreeState().getParameter ("waveform2");
    if (waveform2Param != nullptr)
    {
        int currentValue = static_cast<int> (std::round (waveform2Param->getValue() * 4.0));  // 5 choices
        if (waveform2Selector.getSelectedWaveform() != currentValue)
            waveform2Selector.setSelectedWaveform (juce::jlimit (0, 4, currentValue));
    }
    auto* waveform3Param = audioProcessor.getValueTreeState().getParameter ("waveform3");
    if (waveform3Param != nullptr)
    {
        int currentValue = static_cast<int> (std::round (waveform3Param->getValue() * 4.0));  // 5 choices
        if (waveform3Selector.getSelectedWaveform() != currentValue)
            waveform3Selector.setSelectedWaveform (juce::jlimit (0, 4, currentValue));
    }
    
    // Synchronize RANGE sliders with osc1Footage, osc2Footage, osc3Footage (choice 0–4)
    auto syncRangeSlider = [this] (const char* paramId, juce::Slider& slider) {
        auto* p = audioProcessor.getValueTreeState().getParameter (paramId);
        if (p != nullptr)
        {
            int index = juce::jlimit (0, 4, static_cast<int> (std::round (p->getValue() * 4.0)));
            if (slider.getValue() != index)
                slider.setValue (static_cast<double> (index), juce::dontSendNotification);
        }
    };
    syncRangeSlider ("osc1Footage", osc1RangeSlider);
    syncRangeSlider ("osc2Footage", osc2RangeSlider);
    syncRangeSlider ("osc3Footage", osc3RangeSlider);
    
    // Synchronize arpKeyRootComboBox with parameter
    auto* arpKeyRootParam = audioProcessor.getValueTreeState().getParameter ("arpKeyRoot");
    if (arpKeyRootParam != nullptr)
    {
        int currentValue = static_cast<int> (std::round (arpKeyRootParam->convertFrom0to1 (arpKeyRootParam->getValue())));
        int expectedId = currentValue + 1;  // ComboBox IDs are 1-based
        if (arpKeyRootComboBox.getSelectedId() != expectedId)
            arpKeyRootComboBox.setSelectedId (juce::jlimit (1, 12, expectedId), juce::dontSendNotification);
    }
    
    // Синхронизация комбобокса пресетов с текущим программой (на случай смены хостом)
    int prog = audioProcessor.getCurrentProgramIndex() + 1;
    if (presetComboBox.getSelectedId() != prog)
        presetComboBox.setSelectedId (juce::jlimit (1, 4, prog), juce::dontSendNotification);
    
    // Обновление индикатора уровня у Output (контентная область)
    const int woodStripWidth = 16;
    int kh = juce::jlimit (120, 250, static_cast<int> (getHeight() * 0.18f));
    auto contentForOutput = getLocalBounds().withTrimmedLeft (woodStripWidth).withTrimmedRight (woodStripWidth)
                               .withTrimmedTop (52).withTrimmedBottom (kh + 10);
    auto outputArea = contentForOutput.removeFromRight (130).reduced (10, 20);
    repaint (outputArea.withWidth (14));
    
    // Обновление осциллографа
    const int scopeHeight = 56;
    int scopeTop = getHeight() - kh - 10 - scopeHeight - 5;
    repaint (0, scopeTop, getWidth(), scopeHeight);
}

//==============================================================================
void ModularSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Корпус: градиент сверху вниз (тёмная панель Minimoog)
    juce::ColourGradient chassisGrad (chassisMid, 0.0f, 0.0f,
                                      chassisDark, 0.0f, static_cast<float> (getHeight()), false);
    g.setGradientFill (chassisGrad);
    g.fillAll();

    // Верхняя планка (title bar): серая зона без дублирования названия (оно в заголовке окна)
    auto titleArea = getLocalBounds().removeFromTop (52);
    drawTitleBar (g, titleArea);
    
    // Контент: панели в стиле аппаратуры (выше осциллографа и клавиатуры); учитываем деревянные полосы
    const int woodStripWidth = 16;
    int totalHeight = getHeight();
    int keyboardHeight = juce::jlimit (120, 250, static_cast<int> (totalHeight * 0.18f));
    const int scopeHeight = 56;
    int contentBottom = keyboardHeight + 10 + scopeHeight + 5;  // место под осциллограф + отступ
    auto bounds = getLocalBounds().withTrimmedLeft (woodStripWidth).withTrimmedRight (woodStripWidth)
                    .withTrimmedTop (52).withTrimmedBottom (contentBottom);
    bounds.reduce (20, 20);

    float scale = layoutScale (getWidth(), getHeight());
    int blockSpacing = blockSpacingPx (scale);
    int minCtrl = minControlSize (scale);

    // Сначала резервируем полосу Master VOL (95 px) справа, чтобы правые блоки не перекрывались с ней
    const int masterStripWidth = 95;
    bounds.removeFromRight (masterStripWidth);
    bounds.removeFromRight (blockSpacing);

    int availableWidth = bounds.getWidth();

    const float effectBlockWidthRatio = 0.14f;
    const float synthBlockMaxWidthRatio = 0.40f;
    int effectBlockWidth = juce::jmax (minCtrl * 4, static_cast<int> (availableWidth * effectBlockWidthRatio));

    // Левая колонка (CONTROLLERS, ARPEGGIATOR) — панели в стиле OSC BANK / MIXER
    auto leftCol = bounds.removeFromLeft (effectBlockWidth);
    bounds.removeFromLeft (blockSpacing);
    const int controllersBlockHeight = juce::jlimit (100, static_cast<int> (180.0f * scale),
        juce::jmax (0, leftCol.getHeight() / 4));
    auto controllersBlockPaint = leftCol.removeFromTop (controllersBlockHeight);
    drawHardwarePanel (g, controllersBlockPaint.toFloat().reduced (1));
    leftCol.removeFromTop (blockSpacing);
    int arpBlockHeightPaint = juce::jmin (leftCol.getHeight(), juce::jmax (180, static_cast<int> (220.0f * scale)));
    auto arpBlockPaint = leftCol.removeFromTop (arpBlockHeightPaint);
    drawHardwarePanel (g, arpBlockPaint.toFloat().reduced (1));

    // Центр: сначала блок OSC CONTROL (OSCILLATOR BANK), затем блок SYNTH
    const float oscBlockWidthRatio = 0.20f;
    int oscBlockWidth = juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * oscBlockWidthRatio));
    oscBlockWidth = juce::jmin (oscBlockWidth, juce::jmax (0, bounds.getWidth() - minCtrl * 4));
    juce::Rectangle<int> oscBlock;
    if (oscBlockWidth > 0)
    {
        oscBlock = bounds.removeFromLeft (oscBlockWidth);
        bounds.removeFromLeft (blockSpacing);
        drawHardwarePanel (g, oscBlock.toFloat().reduced (1));
    }
    // Блок MIXER (Minimoog-style: уже OSC — только вертикальные регуляторы)
    int mixerBlockWidth = juce::jmax (minCtrl * 3, static_cast<int> (oscBlockWidth * 0.55f));
    juce::Rectangle<int> mixerBlock;
    if (mixerBlockWidth > 0 && bounds.getWidth() > 0)
    {
        mixerBlock = bounds.removeFromLeft (mixerBlockWidth);
        bounds.removeFromLeft (blockSpacing);
        drawHardwarePanel (g, mixerBlock.toFloat().reduced (1));
    }
    // Блок SYNTH — оставшаяся ширина центра, не более synthBlockMaxWidthRatio
    int synthBlockWidth = juce::jmin (bounds.getWidth(), juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * synthBlockMaxWidthRatio)));
    auto synthBlock = bounds.removeFromLeft (synthBlockWidth);

    // Центр: блок SYNTH
    drawHardwarePanel (g, synthBlock.toFloat().reduced (1));

    // OUTPUT section — панель справа (VOLUME, UNISON, A-440, VOICE DETUNE, POLYPHONIC)
    auto contentForOutput = getLocalBounds().withTrimmedLeft (woodStripWidth).withTrimmedRight (woodStripWidth)
                               .withTrimmedTop (52).withTrimmedBottom (keyboardHeight + 10);
    auto outputArea = contentForOutput.removeFromRight (130).reduced (10, 20);
    drawHardwarePanel (g, outputArea.toFloat().reduced (1), 5.0f);
    // Индикатор уровня выхода: зелёная шкала (peak после Output)
    auto meterStrip = outputArea.withWidth (14);
    float level = audioProcessor.getOutputLevel();
    float maxLevel = 1.5f;
    float norm = juce::jlimit (0.0f, 1.0f, level / maxLevel);
    auto strip = meterStrip.toFloat();
    g.setColour (panelFill.darker (0.3f));
    g.fillRoundedRectangle (strip.reduced (1), 2.0f);
    if (norm > 0.0001f)
    {
        float innerH = juce::jmax (0.0f, strip.getHeight() - 4.0f);
        float barH = juce::jmin (norm * innerH, innerH);
        // Заливка от низа полосы вверх — зелёная индикация выходного уровня
        float barY = strip.getBottom() - 2.0f - barH;
        juce::Rectangle<float> bar (strip.getX() + 2, barY, strip.getWidth() - 4, barH);
        bar = bar.getIntersection (strip.reduced (1));
        if (bar.getHeight() > 0.5f)
        {
            g.setColour (juce::Colour (0xff20c020));  // зелёная индикация Master
            g.fillRoundedRectangle (bar, 1.5f);
        }
    }
    
    // Осциллограф: полоса над клавиатурой (ширина = ровно по клавишам, без пустого места справа)
    int keyboardTop = totalHeight - keyboardHeight;
    int scopeTop = keyboardTop - 10 - scopeHeight - 5;
    int keyboardLeft = woodStripWidth + kWheelsAreaWidth;
    int keyboardWidth = getWidth() - (woodStripWidth * 2) - kWheelsAreaWidth - 10;
    const int numWhiteKeysPaint = 43;
    float keyWidthPaint = static_cast<float> (keyboardWidth) / static_cast<float> (numWhiteKeysPaint);
    keyWidthPaint = juce::jlimit (15.0f, 35.0f, keyWidthPaint);
    int actualKeyboardWidthPaint = juce::roundToInt (keyWidthPaint * numWhiteKeysPaint);
    auto scopeRect = juce::Rectangle<int> (keyboardLeft, scopeTop, actualKeyboardWidthPaint, scopeHeight).reduced (0, 2);
    drawHardwarePanel (g, scopeRect.toFloat().reduced (1), 4.0f);
    const float* scopeData = nullptr;
    int scopeCount = 0;
    audioProcessor.getScopeReadBuffer (&scopeData, &scopeCount);
    if (scopeData != nullptr && scopeCount > 1)
    {
        juce::Path path;
        float innerW = scopeRect.getWidth() - 8.0f;
        float innerH = scopeRect.getHeight() * 0.35f;
        float cy = scopeRect.getCentreY();
        for (int i = 0; i < scopeCount; ++i)
        {
            float x = scopeRect.getX() + 4.0f + (static_cast<float> (i) / (scopeCount - 1)) * innerW;
            float y = cy - scopeData[i] * innerH;
            if (i == 0)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }
        g.setColour (juce::Colour (0xff60c0e0));
        g.strokePath (path, juce::PathStrokeType (1.2f));
    }
    
    // Панель клавиатуры: ровно по ширине клавиш (без пустого места справа от C7)
    auto keybedPanel = juce::Rectangle<int> (keyboardLeft, keyboardTop - 4, actualKeyboardWidthPaint, keyboardHeight + 8);
    drawHardwarePanel (g, keybedPanel.toFloat().reduced (1), 4.0f);

    // Деревянные боковины Minimoog (орех): поверх краёв окна слева и справа (woodStripWidth объявлен выше)
    auto fullBounds = getLocalBounds().toFloat();
    auto leftWood  = fullBounds.removeFromLeft (woodStripWidth);
    auto rightWood = fullBounds.removeFromRight (woodStripWidth);
    juce::ColourGradient woodGradL (woodLight, leftWood.getX(), leftWood.getY(),
                                    woodDark, leftWood.getRight(), leftWood.getY(), false);
    g.setGradientFill (woodGradL);
    g.fillRect (leftWood);
    juce::ColourGradient woodGradR (woodDark, rightWood.getX(), rightWood.getY(),
                                    woodLight, rightWood.getRight(), rightWood.getY(), false);
    g.setGradientFill (woodGradR);
    g.fillRect (rightWood);
}

void ModularSynthAudioProcessorEditor::resized()
{
    // Учитываем деревянные боковины Minimoog (16 px слева и справа)
    const int woodStripWidth = 16;
    auto bounds = getLocalBounds().withTrimmedLeft (woodStripWidth).withTrimmedRight (woodStripWidth);
    int totalHeight = getHeight();
    int totalWidth = bounds.getWidth();

    // Шапка (52 px): PRESET в левой части серой зоны (координаты относительно контентной области)
    auto titleArea = bounds.removeFromTop (52);
    int th = titleArea.getHeight(), m = 6;
    int presetLblW = 48, comboW = juce::jmin (90, titleArea.getWidth() / 5), btnW = 24;
    int x = titleArea.getX() + m;
    presetLabel.setBounds (x, 2, presetLblW, th - 4);
    x += presetLblW + m;
    presetComboBox.setBounds (x, 4, comboW, th - 8);
    x += comboW + m;
    savePresetButton.setBounds (x, 4, btnW, th - 8);
    x += btnW + m;
    loadPresetButton.setBounds (x, 4, btnW, th - 8);
    
    // Высота клавиатуры (15–20% высоты окна, мин. 120, макс. 250 px)
    int keyboardHeight = juce::jlimit (120, 250, static_cast<int> (totalHeight * 0.18f));
    int keyboardTop = totalHeight - keyboardHeight;
    // Клавиатура сдвинута вправо: слева зона под Pitch Bend и Mod Wheel, справа вплотную к краю (минус дерево)
    int keyboardLeft = woodStripWidth + kWheelsAreaWidth;
    int keyboardWidth = getWidth() - (woodStripWidth * 2) - kWheelsAreaWidth - 10;  // 10 px отступ справа
    
    // Ширина клавиши по числу белых клавиш в диапазоне 36–108 (C2–C7): 43 белых клавиши (без пустого места справа)
    const int numWhiteKeys = 43;
    float keyWidth = static_cast<float> (keyboardWidth) / static_cast<float> (numWhiteKeys);
    keyWidth = juce::jlimit (15.0f, 35.0f, keyWidth);
    
    if (midiKeyboard != nullptr)
    {
        // Ширина клавиатуры = ровно по клавишам, без пустого места справа от C7
        int actualKeyboardWidth = juce::roundToInt (keyWidth * numWhiteKeys);
        juce::Rectangle<int> keyboardBounds (keyboardLeft, keyboardTop, actualKeyboardWidth, keyboardHeight);
        midiKeyboard->setBounds (keyboardBounds);
        midiKeyboard->setKeyWidth (keyWidth);
        midiKeyboard->setVisible (true);
        midiKeyboard->setEnabled (true);
        midiKeyboard->setOpaque (true);
        addAndMakeVisible (midiKeyboard.get());
        midiKeyboard->repaint();
    }

    // RANGE | BEND | MOD: три колонки слева от клавиатуры; BEND и MOD — полный размер как раньше
    const int wheelLblH = 18;
    // Колонка RANGE (маленькая ручка рядом с BEND)
    auto rangeArea = juce::Rectangle<int> (woodStripWidth, keyboardTop, kWheelRangeColW, keyboardHeight);
    pitchBendRangeLabel.setBounds (rangeArea.removeFromTop (wheelLblH).reduced (2, 0));
    int rangeKnobSz = juce::jmin (28, rangeArea.getWidth() - 6, rangeArea.getHeight() - 4);
    pitchBendRangeSlider.setBounds (rangeArea.getX() + (rangeArea.getWidth() - rangeKnobSz) / 2,
                                     rangeArea.getY() + (rangeArea.getHeight() - rangeKnobSz) / 2,
                                     rangeKnobSz, rangeKnobSz);
    // Колонка BEND (колесо как было — полная высота)
    auto bendArea = juce::Rectangle<int> (woodStripWidth + kWheelRangeColW, keyboardTop, kWheelBendColW, keyboardHeight);
    pitchBendLabel.setBounds (bendArea.removeFromTop (wheelLblH).reduced (2, 0));
    pitchBendSlider.setBounds (bendArea.reduced (3));
    // Колонка MOD
    auto modArea = juce::Rectangle<int> (woodStripWidth + kWheelRangeColW + kWheelBendColW, keyboardTop, kWheelModColW, keyboardHeight);
    modWheelLabel.setBounds (modArea.removeFromTop (wheelLblH).reduced (2, 0));
    modWheelSlider.setBounds (modArea.reduced (3));
    
    // Контент: выше осциллографа и клавиатуры (полоса осциллографа 56 px + отступ 5 px)
    const int scopeHeight = 56;
    bounds.setBottom (keyboardTop - 10 - scopeHeight - 5);
    bounds.reduce (20, 20);

    float scale = layoutScale (totalWidth, totalHeight);
    int blockSpacing = blockSpacingPx (scale);
    int minCtrl = minControlSize (scale);

    // Резервируем полосу OUTPUT (130 px) справа — так же, как в paint()
    const int outputStripWidth = 130;
    bounds.removeFromRight (outputStripWidth);
    bounds.removeFromRight (blockSpacing);

    // Адаптивные размеры от размера окна (пропорциональное масштабирование)
    int availableWidth = bounds.getWidth();
    int headerH = sectionHeaderHeight (scale);

    const float effectBlockWidthRatio = 0.14f;
    const float synthBlockMaxWidthRatio = 0.40f;
    int effectBlockWidth = juce::jmax (minCtrl * 4, static_cast<int> (availableWidth * effectBlockWidthRatio));

    auto leftCol = bounds.removeFromLeft (effectBlockWidth);
    bounds.removeFromLeft (blockSpacing);

    // Центр: блок OSC CONTROL (OSCILLATOR BANK), блок MIXER, затем блок SYNTH — те же коэффициенты, что и в paint()
    const float oscBlockWidthRatio = 0.20f;
    int oscBlockWidth = juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * oscBlockWidthRatio));
    oscBlockWidth = juce::jmin (oscBlockWidth, juce::jmax (0, bounds.getWidth() - minCtrl * 4));
    juce::Rectangle<int> oscBlock;
    if (oscBlockWidth > 0)
    {
        oscBlock = bounds.removeFromLeft (oscBlockWidth);
        bounds.removeFromLeft (blockSpacing);
    }
    int mixerBlockWidth = juce::jmax (minCtrl * 3, static_cast<int> (oscBlockWidth * 0.55f));
    juce::Rectangle<int> mixerBlock;
    if (mixerBlockWidth > 0 && bounds.getWidth() > 0)
    {
        mixerBlock = bounds.removeFromLeft (mixerBlockWidth);
        bounds.removeFromLeft (blockSpacing);
    }
    int synthBlockWidth = juce::jmin (bounds.getWidth(), juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * synthBlockMaxWidthRatio)));
    auto synthBlock = bounds.removeFromLeft (synthBlockWidth);

    // CONTROLLERS block (Minimoog): верхний ряд — TUNE, OSC MOD, FILTER MOD; нижний — GLIDE, MOD. MIX
    const int controllersBlockHeight = juce::jlimit (100, static_cast<int> (180.0f * scale),
        juce::jmax (0, leftCol.getHeight() / 4));
    auto controllersBlock = leftCol.removeFromTop (controllersBlockHeight);
    placeSectionHeader (controllersBlock, controllersSectionLabel, headerH);
    controllersBlock.reduce (5, 5);
    int ctrlRowH = juce::jmax (36, controllersBlock.getHeight() / 3);
    int ctrlColW = controllersBlock.getWidth() / 3;  // 3 колонки как на Minimoog
    ctrlColW = juce::jlimit (minCtrl, 70, ctrlColW);
    int ctrlLblH = juce::jmin (14, ctrlRowH / 4);
    // Верхний ряд: TUNE (центр/слева), OSCILLATOR MODULATION, FILTER MODULATION
    auto ctrlRow1 = controllersBlock.removeFromTop (juce::jmin (ctrlRowH, controllersBlock.getHeight()));
    int r1x = controllersBlock.getX();
    placeKnobSlot (ctrlRow1.withWidth (ctrlColW).withX (r1x), tuneLabel, tuneSlider, ctrlLblH);
    placeSlot (ctrlRow1.withWidth (ctrlColW).withX (r1x + ctrlColW), oscModLabel, oscModToggle, ctrlLblH);
    placeSlot (ctrlRow1.withWidth (ctrlColW).withX (r1x + 2 * ctrlColW), filterModLabel, filterModToggle, ctrlLblH);
    // Нижний ряд: GLIDE (слева), MOD. MIX (справа)
    auto ctrlRow2 = controllersBlock.removeFromTop (juce::jmin (ctrlRowH, controllersBlock.getHeight()));
    int r2x = controllersBlock.getX();
    placeKnobSlot (ctrlRow2.withWidth (ctrlColW).withX (r2x), glideTimeLabel, glideTimeSlider, ctrlLblH);
    placeKnobSlot (ctrlRow2.withWidth (ctrlColW).withX (r2x + 2 * ctrlColW), modMixLabel, modMixSlider, ctrlLblH);
    
    leftCol.removeFromTop (blockSpacing);

    // Блок арпеджиатора: занимает оставшееся место левой колонки
    int arpBlockHeight = juce::jmin (leftCol.getHeight(), juce::jmax (180, static_cast<int> (220.0f * scale)));
    auto arpBlockArea = leftCol.removeFromTop (arpBlockHeight).reduced (5);
    const int arpHeaderH = 20;
    arpSectionLabel.setBounds (arpBlockArea.removeFromTop (arpHeaderH).reduced (2, 0));
    arpBlockArea.reduce (5, 5);
    auto arpLeftCol = arpBlockArea.removeFromLeft (arpBlockArea.getWidth() / 2);
    auto arpRightCol = arpBlockArea;
    const int arpLeftRows = 3, arpRightRows = 4;
    int arpLeftRowH = arpLeftCol.getHeight() / arpLeftRows;
    int arpRightRowH = arpRightCol.getHeight() / arpRightRows;
    auto placeArpRow = [&] (juce::Rectangle<int>& col, juce::Label& lbl, juce::Component& ctrl, bool isCombo, int rowH)
    {
        int h = juce::jmin (rowH, col.getHeight());
        if (h <= 0) return;
        int lh = juce::jmin (18, h / 4);
        lbl.setBounds (col.removeFromTop (lh));
        int ch = juce::jmin (rowH - lh - 2, col.getHeight());
        if (ch <= 0) return;
        if (isCombo)
            ctrl.setBounds (col.removeFromTop (ch).reduced (3, 2));
        else
            ctrl.setBounds (col.removeFromTop (ch).reduced (3));
    };
    placeArpRow (arpLeftCol, arpEnabledLabel, arpEnabledButton, true, arpLeftRowH);
    placeArpRow (arpLeftCol, arpPatternLabel, arpPatternComboBox, true, arpLeftRowH);
    placeArpRow (arpLeftCol, arpTempoLabel, arpTempoSlider, false, arpLeftRowH);
    placeArpRow (arpRightCol, arpGateTimeLabel, arpGateTimeSlider, false, arpRightRowH);
    placeArpRow (arpRightCol, arpOctaveRangeLabel, arpOctaveRangeSlider, false, arpRightRowH);
    placeArpRow (arpRightCol, arpChordTypeLabel, arpChordTypeComboBox, true, arpRightRowH);
    placeArpRow (arpRightCol, arpKeyRootLabel, arpKeyRootComboBox, true, arpRightRowH);

    // Блок OSC CONTROL (OSCILLATOR BANK): заголовок, 3 ряда — надпись по центру, RANGE + WAVEFORM (5 волн); без GLIDE и FREQUENCY
    if (oscBlock.getWidth() > 0 && oscBlock.getHeight() > 0)
    {
        const int oscHeaderH = 24;
        oscControlSectionLabel.setBounds (oscBlock.removeFromTop (oscHeaderH).reduced (5, 0));
        oscBlock.reduce (6, 6);
        constexpr int oscRowCount = 3;
        int oscRowH = juce::jmax (50, oscBlock.getHeight() / oscRowCount);
        int oscSlotW = juce::jmax (28, oscBlock.getWidth() / 3);  // 3 колонки: RANGE, WAVEFORM, SYNC (osc1) / FREQUENCY (osc2, osc3)
        int oscLblH = 16;

        // Row 1 — OSCILLATOR - 1: RANGE, WAVEFORM, SYNC
        auto r1 = oscBlock.removeFromTop (juce::jmin (oscRowH, oscBlock.getHeight()));
        auto labelRow1 = r1.removeFromTop (oscLblH);
        osc1RowLabel.setBounds (labelRow1);
        int lh = juce::jmin (14, r1.getHeight() / 4);
        int r1x = r1.getX();
        placeKnobSlot (r1.withWidth (oscSlotW).withX (r1x), osc1RangeLabel, osc1RangeSlider, lh);
        placeSlot (r1.withWidth (oscSlotW).withX (r1x + oscSlotW), waveformLabel, waveformSelector, lh);
        // SYNC toggle in third slot (label on top, toggle below)
        auto syncSlot = r1.withWidth (oscSlotW).withX (r1x + 2 * oscSlotW);
        osc1SyncLabel.setBounds (syncSlot.removeFromTop (lh));
        auto toggleArea = syncSlot.reduced (8, 4);
        int toggleSide = juce::jmin (32, toggleArea.getWidth(), toggleArea.getHeight());
        osc1SyncToggle.setBounds (toggleArea.getX() + (toggleArea.getWidth() - toggleSide) / 2,
                                  toggleArea.getY() + (toggleArea.getHeight() - toggleSide) / 2,
                                  toggleSide, toggleSide);

        // Row 2 — OSCILLATOR - 2: RANGE, WAVEFORM, FREQUENCY
        auto r2 = oscBlock.removeFromTop (juce::jmin (oscRowH, oscBlock.getHeight()));
        auto labelRow2 = r2.removeFromTop (oscLblH);
        osc2RowLabel.setBounds (labelRow2);
        lh = juce::jmin (14, r2.getHeight() / 4);
        int r2x = r2.getX();
        placeKnobSlot (r2.withWidth (oscSlotW).withX (r2x), osc2RangeLabel, osc2RangeSlider, lh);
        placeSlot (r2.withWidth (oscSlotW).withX (r2x + oscSlotW), waveform2Label, waveform2Selector, lh);
        placeKnobSlot (r2.withWidth (oscSlotW).withX (r2x + 2 * oscSlotW), osc2DetuneLabel, osc2DetuneSlider, lh);

        // Row 3 — OSCILLATOR - 3: RANGE, WAVEFORM, FREQUENCY
        auto r3 = oscBlock.removeFromTop (juce::jmin (oscRowH, oscBlock.getHeight()));
        auto labelRow3 = r3.removeFromTop (oscLblH);
        osc3RowLabel.setBounds (labelRow3);
        lh = juce::jmin (14, r3.getHeight() / 4);
        int r3x = r3.getX();
        placeKnobSlot (r3.withWidth (oscSlotW).withX (r3x), osc3RangeLabel, osc3RangeSlider, lh);
        placeSlot (r3.withWidth (oscSlotW).withX (r3x + oscSlotW), waveform3Label, waveform3Selector, lh);
        placeKnobSlot (r3.withWidth (oscSlotW).withX (r3x + 2 * oscSlotW), osc3DetuneLabel, osc3DetuneSlider, lh);
    }

    // Блок MIXER (Minimoog-style): вертикальное расположение — Osc 2, Osc 3, Noise, Vol
    if (mixerBlock.getWidth() > 0 && mixerBlock.getHeight() > 0)
    {
        const int mixerHeaderH = 24;
        mixerSectionLabel.setBounds (mixerBlock.removeFromTop (mixerHeaderH).reduced (5, 0));
        mixerBlock.reduce (6, 6);
        int mixerRowH = juce::jmax (40, mixerBlock.getHeight() / 4);
        int lh = juce::jmin (14, mixerRowH / 4);
        auto mixRow1 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (mixRow1, osc2MixLabel, osc2MixSlider, lh);
        auto mixRow2 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (mixRow2, osc3MixLabel, osc3MixSlider, lh);
        auto mixRow3 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (mixRow3, subOscMixLabel, subOscMixSlider, lh);
        auto mixRow4 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (mixRow4, amplitudeLabel, amplitudeSlider, lh);
    }

    // Center: SYNTH block — FILTER + LOUDNESS COUNTER
    synthSectionLabel.setBounds (synthBlock.removeFromTop (headerH).reduced (10, 0));
    synthBlock.reduce (10, 10);
    
    const int minRowH = 34;
    const int blockHeaderH = 20;
    const int minRowsTotal = blockHeaderH + minRowH * 3 + blockHeaderH + minRowH + 30;  // FILTER (header+2 rows) + LOUDNESS (header+1 row)
    int envelopeDisplayHeight = juce::jmax (70, synthBlock.getHeight() / 5);
    envelopeDisplayHeight = juce::jmin (envelopeDisplayHeight, juce::jmax (0, synthBlock.getHeight() - minRowsTotal));
    auto envelopeDisplayArea = synthBlock.removeFromBottom (envelopeDisplayHeight);
    envelopeDisplayArea.reduce (5, 5);

    int restH = synthBlock.getHeight();
    int synthRowHeight = juce::jmax (minRowH, (restH - blockHeaderH * 2 - 10) / 3);  // 3 rows total
    int synthItemWidth = synthBlock.getWidth() / 3;  // 3 columns per row
    synthItemWidth = juce::jlimit (36, 90, synthItemWidth);

    auto placeSynthCell = [&] (juce::Rectangle<int>& row, int cellWidth, juce::Label& lbl, juce::Component& ctrl) {
        auto cell = row.removeFromLeft (cellWidth);
        int lh = juce::jmin (18, cell.getHeight() / 4);
        lbl.setBounds (cell.removeFromTop (lh));
        int knobSize = juce::jmin (kStandardKnobSize, cell.getWidth() - 6, juce::jmax (0, cell.getHeight() - 6));
        if (knobSize > 0) {
            int x = cell.getX() + (cell.getWidth() - knobSize) / 2;
            int y = cell.getY() + (cell.getHeight() - knobSize) / 2;
            ctrl.setBounds (x, y, knobSize, knobSize);
        }
    };

    // FILTER block: header + row1 (Cutoff Frequency, Emphasis, Amount of Contour) + row2 (Attack Time, Decay Time, Sustain level)
    filterBlockLabel.setBounds (synthBlock.removeFromTop (blockHeaderH).reduced (5, 0));
    auto filterRow1 = synthBlock.removeFromTop (juce::jmin (synthRowHeight, synthBlock.getHeight()));
    int w1 = filterRow1.getWidth() / 3;
    placeSynthCell (filterRow1, w1, filterCutoffLabel, filterCutoffSlider);
    placeSynthCell (filterRow1, w1, filterResonanceLabel, filterResonanceSlider);
    placeSynthCell (filterRow1, filterRow1.getWidth(), adsrToFilterLabel, adsrToFilterSlider);  // remainder
    auto filterRow2 = synthBlock.removeFromTop (juce::jmin (synthRowHeight, synthBlock.getHeight()));
    int w2 = filterRow2.getWidth() / 3;
    placeSynthCell (filterRow2, w2, attackLabel, attackSlider);
    placeSynthCell (filterRow2, w2, decayLabel, decaySlider);
    placeSynthCell (filterRow2, filterRow2.getWidth(), sustainLabel, sustainSlider);

    synthBlock.removeFromTop (6);  // spacing between blocks

    // LOUDNESS COUNTER block: header + row (Attack Time, Decay Time, Sustain level)
    loudnessBlockLabel.setBounds (synthBlock.removeFromTop (blockHeaderH).reduced (5, 0));
    auto loudnessRow = synthBlock.removeFromTop (juce::jmin (synthRowHeight, synthBlock.getHeight()));
    int w3 = loudnessRow.getWidth() / 3;
    placeSynthCell (loudnessRow, w3, loudnessAttackLabel, loudnessAttackSlider);
    placeSynthCell (loudnessRow, w3, loudnessDecayLabel, loudnessDecaySlider);
    placeSynthCell (loudnessRow, loudnessRow.getWidth(), loudnessSustainLabel, loudnessSustainSlider);

    envelopeDisplay.setBounds (envelopeDisplayArea);

    // OUTPUT section (right side): VOLUME, UNISON, A-440, VOICE DETUNE, POLYPHONIC
    auto contentForOutput = getLocalBounds().withTrimmedLeft (woodStripWidth).withTrimmedRight (woodStripWidth)
                               .withTrimmedTop (52).withTrimmedBottom (keyboardHeight + 10);
    auto outputBlock = contentForOutput.removeFromRight (outputStripWidth).reduced (10, 20);
    outputBlock.removeFromLeft (14);  // место под индикатор уровня (рисуется в paint)
    
    const int outHeaderH = 22;
    const int outRowH = juce::jmax (36, (outputBlock.getHeight() - outHeaderH - 20) / 3);
    outputSectionLabel.setBounds (outputBlock.removeFromTop (outHeaderH).reduced (2, 0));
    outputBlock.removeFromTop (4);
    
    // Row 1: VOLUME (knob) + UNISON (toggle)
    auto outRow1 = outputBlock.removeFromTop (outRowH);
    int outColW = outRow1.getWidth() / 2;
    int outLh = juce::jmin (14, outRow1.getHeight() / 4);
    placeKnobSlot (outRow1.withWidth (outColW).withX (outRow1.getX()), masterVolumeLabel, masterVolumeSlider, outLh);
    auto unisonSlot = outRow1.withWidth (outColW).withX (outRow1.getX() + outColW);
    unisonLabel.setBounds (unisonSlot.removeFromTop (outLh));
    int toggleSz = juce::jmin (28, unisonSlot.getWidth() - 6, unisonSlot.getHeight() - 4);
    unisonToggle.setBounds (unisonSlot.getX() + (unisonSlot.getWidth() - toggleSz) / 2,
                             unisonSlot.getY() + (unisonSlot.getHeight() - toggleSz) / 2, toggleSz, toggleSz);
    
    // Row 2: A-440 (небольшая тёмная кнопка по центру)
    auto outRow2 = outputBlock.removeFromTop (outRowH);
    a440Label.setBounds (outRow2.removeFromTop (outLh));
    const int a440W = 52, a440H = 22;
    a440Button.setBounds (outRow2.getX() + (outRow2.getWidth() - a440W) / 2,
                          outRow2.getY() + (outRow2.getHeight() - a440H) / 2, a440W, a440H);
    
    // Row 3: VOICE DETUNE (knob) + POLYPHONIC (toggle)
    auto outRow3 = outputBlock.removeFromTop (outRowH);
    placeKnobSlot (outRow3.withWidth (outColW).withX (outRow3.getX()), voiceDetuneLabel, voiceDetuneSlider, outLh);
    auto polySlot = outRow3.withWidth (outColW).withX (outRow3.getX() + outColW);
    polyphonicLabel.setBounds (polySlot.removeFromTop (outLh));
    int polyToggleSz = juce::jmin (28, polySlot.getWidth() - 6, polySlot.getHeight() - 4);
    polyphonicToggle.setBounds (polySlot.getX() + (polySlot.getWidth() - polyToggleSz) / 2,
                                 polySlot.getY() + (polySlot.getHeight() - polyToggleSz) / 2, polyToggleSz, polyToggleSz);
    
    repaint();
}

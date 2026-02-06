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
    static constexpr int kStandardKnobSize = 44;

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

    /** Слот для ручки (rotary): лейбл сверху, ручка по центру. Добавлен отступ для кольца и шкалы Master Volume. */
    static constexpr int kKnobPadding = 14;  // отступ для кольца (обрезка убрана, шкала Master Volume внутри)
    void placeKnobSlot (juce::Rectangle<int> slot, juce::Label& lbl, juce::Component& ctrl, int maxLblH)
    {
        if (slot.getWidth() <= 0 || slot.getHeight() <= 0) return;
        int lh = juce::jmin (maxLblH, slot.getHeight() / 4);
        lbl.setBounds (slot.removeFromTop (lh));
        int knobSize = juce::jmin (kStandardKnobSize, slot.getWidth() - 2 * kKnobPadding, juce::jmax (0, slot.getHeight() - 2 * kKnobPadding));
        if (knobSize <= 0) return;
        int totalSize = knobSize + 2 * kKnobPadding;
        int x = slot.getX() + (slot.getWidth() - totalSize) / 2;
        int y = slot.getY() + (slot.getHeight() - totalSize) / 2;
        ctrl.setBounds (x, y, totalSize, totalSize);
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
void ModularSynthAudioProcessorEditor::MidiLearnTargetListener::mouseDown (const juce::MouseEvent& e)
{
    if (proc != nullptr && e.eventComponent != nullptr && e.eventComponent->getComponentID().isNotEmpty())
        proc->setMidiLearnTarget (e.eventComponent->getComponentID());
}

ModularSynthAudioProcessorEditor::ModularSynthAudioProcessorEditor (ModularSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    midiLearnTargetListener.proc = &audioProcessor;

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
    
    // RANGE (Minimoog 32'–2'): только обозначение диапазона в попапе, без лишних цифр и символов
    auto setupRangeKnob = [this] (juce::Slider& slider, juce::Label& label, const juce::String& paramId)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange (0.0, 4.0, 1.0);  // 5 позиций: 32', 16', 8', 4', 2'
        slider.setValue (1.0);  // 16' по умолчанию
        slider.setSliderSnapsToMousePosition (false);
        slider.setTextValueSuffix (juce::String());  // без суффикса — только текст из textFromValueFunction
        slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4a90e2));
        slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
        slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe0e0e0));
        slider.setPopupDisplayEnabled (false, false, this, 20);  // попап только через parameterChanged (мышь + MIDI)
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.textFromValueFunction = [] (double v) {
            int i = juce::jlimit (0, 4, static_cast<int> (std::round (v)));
            switch (i)
            {
                case 0: return juce::String ("32'");
                case 1: return juce::String ("16'");
                case 2: return juce::String ("8'");
                case 3: return juce::String ("4'");
                default: return juce::String ("2'");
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
        slider.setPopupDisplayEnabled (false, false, this, 20);  // попап только через parameterChanged (мышь + MIDI)
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        addAndMakeVisible (slider);
        
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (fontHeight (9.0f));
        label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible (label);
    };
    
    // Osc 1 SYNC (toggle: phase reset on note-on when on)
    osc1SyncLabel.setText ("FREQ SYNC", juce::dontSendNotification);
    osc1SyncLabel.setJustificationType (juce::Justification::centred);
    osc1SyncLabel.setFont (fontHeight (9.0f));
    osc1SyncLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (osc1SyncLabel);
    osc1SyncToggle.setButtonText ("");
    osc1SyncToggle.setTooltip ("Frequency Sync: when on, OSC-2 and OSC-3 match OSC-1 pitch");
    addAndMakeVisible (osc1SyncToggle);
    
    // Oscillator 2 Mix Knob
    setupKnob (osc2MixSlider, osc2MixLabel, "MIX", "Osc 2 mix (0–10)");
    osc2MixSlider.setRange (0.0, 1.0, 0.01);
    osc2MixSlider.setValue (0.0);
    
    // Oscillator 2 Detune Knob
    setupKnob (osc2DetuneSlider, osc2DetuneLabel, "COARSE", "Coarse: detune OSC-2 relative to base pitch (±12 semitones); ignored when Frequency Sync is on");
    osc2DetuneSlider.setRange (-12.0, 12.0, 0.1);
    osc2DetuneSlider.setValue (0.0);
    
    // Oscillator 3 (Minimoog-style third VCO) Mix и Detune
    setupKnob (osc3MixSlider, osc3MixLabel, "MIX", "Osc 3 mix (0–1)");
    osc3MixSlider.setRange (0.0, 1.0, 0.01);
    osc3MixSlider.setValue (0.0);
    setupKnob (osc3DetuneSlider, osc3DetuneLabel, "COARSE", "Coarse: detune OSC-3 relative to base pitch (±12 semitones); ignored when Frequency Sync is on");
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
    
    oscModToggle.setButtonText ("");
    oscModToggle.setTooltip ("Oscillator Modulation: route Mod Wheel to pitch");
    addAndMakeVisible (oscModToggle);
    oscModLabel.setText ("OSC MOD", juce::dontSendNotification);
    oscModLabel.setJustificationType (juce::Justification::centred);
    oscModLabel.setFont (fontHeight (9.0f));
    oscModLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (oscModLabel);
    
    filterModToggle.setButtonText ("");
    filterModToggle.setTooltip ("Filter Modulation: route Mod Wheel to filter cutoff");
    addAndMakeVisible (filterModToggle);
    filterModLabel.setText ("FILTER MOD", juce::dontSendNotification);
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
    amplitudeSlider.setValue (0.85);
    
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
        slider.setPopupDisplayEnabled (false, false, this, 20);  // попап только через parameterChanged (мышь + MIDI)
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        addAndMakeVisible (slider);
        
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (fontHeight (9.0f));
        label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible (label);
    };
    
    // ADSR Envelope section (Nord Stage 3 style: 0-10 seconds) — defaults match createParameterLayout
    setupSlider (attackSlider, attackLabel, "ATTACK", "Attack time (10 ms – 10 s)");
    attackSlider.setRange (0.0, 10.0, 0.01);
    attackSlider.setValue (0.01);
    attackSlider.textFromValueFunction = [](double value) { 
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s"; 
    };
    
    setupSlider (decaySlider, decayLabel, "DECAY", "Decay time (10 ms – 10 s)");
    decaySlider.setRange (0.0, 10.0, 0.01);
    decaySlider.setValue (0.3);
    decaySlider.textFromValueFunction = [](double value) { 
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s"; 
    };
    
    // Sustain: same style as other knobs (no value display under knob)
    setupSlider (sustainSlider, sustainLabel, "SUSTAIN", "Sustain level (0–100%)");
    sustainSlider.setRange (0.0, 100.0, 0.1);
    sustainSlider.setValue (70.0);  // Default: 70% (matches createParameterLayout)
    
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
    
    // LOUDNESS COUNTER (VCA): Attack — объём постепенно увеличивается; Decay — затухает при удержании; Sustain — уровень до отпускания
    setupSlider (loudnessAttackSlider, loudnessAttackLabel, "ATTACK", "Loudness Attack: объём звука постепенно увеличивается (0–10 s)");
    loudnessAttackSlider.setRange (0.0, 10.0, 0.01);
    loudnessAttackSlider.setValue (0.01);
    loudnessAttackSlider.textFromValueFunction = [](double value) {
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s";
    };
    setupSlider (loudnessDecaySlider, loudnessDecayLabel, "DECAY", "Loudness Decay: объём постепенно затухает при удержании ноты (0–10 s)");
    loudnessDecaySlider.setRange (0.0, 10.0, 0.01);
    loudnessDecaySlider.setValue (0.3);
    loudnessDecaySlider.textFromValueFunction = [](double value) {
        if (value < 0.01) return juce::String ("0");
        return juce::String (value, 2) + "s";
    };
    setupSlider (loudnessSustainSlider, loudnessSustainLabel, "SUSTAIN", "Loudness Sustain: уровень громкости до отпускания клавиши (0–100%)");
    loudnessSustainSlider.setRange (0.0, 100.0, 0.1);
    loudnessSustainSlider.setValue (70.0);
    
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
        audioProcessor.getValueTreeState(), "loudnessAttack", loudnessAttackSlider);
    loudnessDecayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "loudnessDecay", loudnessDecaySlider);
    loudnessSustainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "loudnessSustain", loudnessSustainSlider);
    
    // Output section: VOLUME (0–100%), UNISON, A-440, VOICE DETUNE, POLYPHONIC
    setupKnob (masterVolumeSlider, masterVolumeLabel, "VOLUME", "Output level (0–100%)");
    masterVolumeSlider.setRange (0.0, 100.0, 0.5);
    masterVolumeSlider.setValue (70.0);
    masterVolumeSlider.textFromValueFunction = [] (double v) { return juce::String (static_cast<int> (v)) + "%"; };
    
    unisonLabel.setText ("UNISON", juce::dontSendNotification);
    unisonLabel.setJustificationType (juce::Justification::centred);
    unisonLabel.setFont (fontHeight (9.0f));
    unisonLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (unisonLabel);
    unisonToggle.setButtonText ("");
    unisonToggle.setTooltip ("Unison: stack multiple voices per note with detune");
    addAndMakeVisible (unisonToggle);
    
    a440Label.setVisible (false);
    a440Button.setComponentID ("a440");
    a440Button.setButtonText ("A-440");
    a440Button.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffb0b4b8));
    a440Button.setClickingTogglesState (true);
    a440Button.setTooltip ("Play reference tone A4 (440 Hz); press again to stop");
    a440Button.onClick = [this] {
        a440Playing = !a440Playing;
        if (a440Playing)
        {
            audioProcessor.getMidiKeyboardState().noteOn (1, 69, 1.0f);  // A4, channel 1
            a440Button.setToggleState (true, juce::dontSendNotification);
        }
        else
        {
            audioProcessor.getMidiKeyboardState().noteOff (1, 69, 1.0f);
            audioProcessor.stopNote (69);  // немедленно отпустить ноту A4
            a440Button.setToggleState (false, juce::dontSendNotification);
        }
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

    addAndMakeVisible (levelMeter);

    // Pitch Bend и Mod Wheel (Minimoog-style, слева от клавиатуры)
    auto setupWheel = [this] (juce::Slider& slider, juce::Label& label, const juce::String& labelText,
                              double minVal, double maxVal, double defaultVal, const juce::String& tooltip)
    {
        slider.setSliderStyle (juce::Slider::LinearVertical);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange (minVal, maxVal, (maxVal - minVal) > 2.0 ? 0.01 : 0.001);
        slider.setValue (defaultVal);
        slider.setPopupDisplayEnabled (false, false, this, 20);  // попап только через parameterChanged (мышь + MIDI)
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
    modWheelSlider.textFromValueFunction = [] (double v) { return juce::String (juce::jlimit (0, 127, static_cast<int> (std::round (v * 127.0)))); };
    modWheelSlider.setComponentID ("modWheel");
    
    // Банк пресетов: отдельный блок «PRESET» в левой колонке (над EFFECT 1)
    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType (juce::Justification::centred);
    presetLabel.setFont (fontHeight (12.0f));
    presetLabel.setColour (juce::Label::textColourId, juce::Colour (0xff90e24a));
    addAndMakeVisible (presetLabel);
    refreshPresetCombo();
    presetComboBox.onChange = [this] {
        int id = presetComboBox.getSelectedId();
        audioProcessor.setSelectedPresetId (id);
        if (id >= 1 && id <= 14)
        {
            audioProcessor.setCurrentProgram (id - 1);
        }
        else if (id >= 15)
        {
            audioProcessor.loadUserPreset (id - 15);
        }
    };
    presetComboBox.setTooltip ("Select preset; save new with Save button");
    addAndMakeVisible (presetComboBox);
    
    savePresetButton.setButtonText ("");
    savePresetButton.setComponentID ("savePreset");
    savePresetButton.setTooltip ("Save preset (new or replace selected)");
    savePresetButton.onClick = [this] {
        int curId = audioProcessor.getSelectedPresetId();
        juce::String currentName = (curId >= 15) ? audioProcessor.getUserPresetName (curId - 15) : juce::String();
        auto* aw = new juce::AlertWindow ("Save Preset", "Enter preset name:",
            juce::MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("name", currentName, "Preset name", false);
        aw->getTextEditor ("name")->setSelectAllWhenFocused (true);
        aw->addButton ("Save", 1);
        aw->addButton ("Cancel", 0);
        aw->setEscapeKeyCancels (true);
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw, curId] (int r)
        {
            juce::String name = (r == 1) ? aw->getTextEditorContents ("name").trim() : juce::String();
            if (r != 1 || name.isEmpty())
                { delete aw; return; }
            int userIdx = (curId >= 15) ? (curId - 15) : -1;
            juce::String existingName = (userIdx >= 0) ? audioProcessor.getUserPresetName (userIdx) : juce::String();
            if (userIdx >= 0 && name == existingName)
            {
                if (! juce::NativeMessageBox::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon,
                    "Replace Preset", "Replace preset \"" + name + "\" with current settings?",
                    this, nullptr))
                    { delete aw; return; }
                juce::MemoryBlock block;
                audioProcessor.getPresetState (block);
                audioProcessor.replaceUserPreset (userIdx, block);
            }
            else
            {
                juce::MemoryBlock block;
                audioProcessor.getPresetState (block);
                audioProcessor.addUserPreset (name, block);
                refreshPresetCombo();
                int newId = 15 + audioProcessor.getNumUserPresets() - 1;
                audioProcessor.setSelectedPresetId (newId);
                presetComboBox.setSelectedId (newId, juce::sendNotification);
            }
            juce::Component::SafePointer<ModularSynthAudioProcessorEditor> sp (this);
            juce::Timer::callAfterDelay (400, [sp] { if (sp != nullptr) sp->savePresetButton.repaint(); });
            delete aw;
        }));
    };
    addAndMakeVisible (savePresetButton);

    // MIDI Learn: привязка CC к параметрам без DAW (клик по контролу → следующий CC привязывается к нему)
    midiLearnButton.setButtonText ("MIDI Learn");
    midiLearnButton.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    midiLearnButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff90e24a));
    midiLearnButton.setColour (juce::ToggleButton::tickDisabledColourId, juce::Colours::grey);
    midiLearnButton.onClick = [this] { audioProcessor.setMidiLearnMode (midiLearnButton.getToggleState()); };
    midiLearnButton.setTooltip ("Enable MIDI Learn: click a control, then move a hardware knob to bind it.");
    addAndMakeVisible (midiLearnButton);
    midiLearnLabel.setText ("Click control, then move knob", juce::dontSendNotification);
    midiLearnLabel.setJustificationType (juce::Justification::centredLeft);
    midiLearnLabel.setFont (fontHeight (9.0f));
    midiLearnLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    midiLearnLabel.setTooltip ("When MIDI Learn is on, click any control then move a controller knob to assign.");
    addAndMakeVisible (midiLearnLabel);
    midiLearnButton.setToggleState (audioProcessor.getMidiLearnMode(), juce::dontSendNotification);
    
    // Section title labels
    // Minimoog-style: MODIFIER = VCF (filter) + VCA (amplifier/contour)
    synthSectionLabel.setText ("MODIFIER (VCF / VCA)", juce::dontSendNotification);
    synthSectionLabel.setJustificationType (juce::Justification::centred);
    synthSectionLabel.setFont (fontHeight (12.0f));
    synthSectionLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (synthSectionLabel);
    
    filterBlockLabel.setText ("FILTER (VCF)", juce::dontSendNotification);
    filterBlockLabel.setJustificationType (juce::Justification::centred);
    filterBlockLabel.setFont (fontHeight (11.0f));
    filterBlockLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (filterBlockLabel);
    
    loudnessBlockLabel.setText ("CONTOUR (VCA)", juce::dontSendNotification);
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

    // Arpeggiator section
    arpeggiatorSectionLabel.setText ("ARPEGGIATOR", juce::dontSendNotification);
    arpeggiatorSectionLabel.setJustificationType (juce::Justification::centred);
    arpeggiatorSectionLabel.setFont (fontHeight (12.0f));
    arpeggiatorSectionLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (arpeggiatorSectionLabel);

    arpEnableLabel.setText ("ON", juce::dontSendNotification);
    arpEnableLabel.setJustificationType (juce::Justification::centred);
    arpEnableLabel.setFont (fontHeight (9.0f));
    arpEnableLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpEnableLabel);
    arpEnableToggle.setButtonText ("");
    arpEnableToggle.setTooltip ("Arpeggiator on/off");
    addAndMakeVisible (arpEnableToggle);

    arpModeLabel.setText ("MODE", juce::dontSendNotification);
    arpModeLabel.setJustificationType (juce::Justification::centred);
    arpModeLabel.setFont (fontHeight (9.0f));
    arpModeLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpModeLabel);
    arpModeCombo.addItem ("Up", 1);
    arpModeCombo.addItem ("Down", 2);
    arpModeCombo.addItem ("UpDown", 3);
    arpModeCombo.addItem ("Random", 4);
    arpModeCombo.addItem ("Custom", 5);
    arpModeCombo.setSelectedId (1, juce::dontSendNotification);
    arpModeCombo.setTooltip ("Arpeggiator pattern: Up, Down, UpDown, Random, Custom");
    addAndMakeVisible (arpModeCombo);

    setupKnob (arpTempoSlider, arpTempoLabel, "TEMPO", "Arpeggiator tempo (60–300 BPM)");
    arpTempoSlider.setRange (60.0, 300.0, 1.0);
    arpTempoSlider.setValue (120.0);
    arpTempoSlider.textFromValueFunction = [] (double v) { return juce::String (static_cast<int> (v)) + " BPM"; };

    setupKnob (arpGateSlider, arpGateLabel, "GATE", "Note gate (10–100% of step)");
    arpGateSlider.setRange (0.1, 1.0, 0.01);
    arpGateSlider.setValue (0.8);
    arpGateSlider.textFromValueFunction = [] (double v) { return juce::String (static_cast<int> (v * 100)) + "%"; };

    setupKnob (arpOctavesSlider, arpOctavesLabel, "OCTAVES", "Octave range (1–4)");
    arpOctavesSlider.setRange (1.0, 4.0, 1.0);
    arpOctavesSlider.setValue (1.0);
    arpOctavesSlider.textFromValueFunction = [] (double v) { return juce::String (static_cast<int> (v)); };

    arpHostSyncLabel.setText ("HOST SYNC", juce::dontSendNotification);
    arpHostSyncLabel.setJustificationType (juce::Justification::centred);
    arpHostSyncLabel.setFont (fontHeight (9.0f));
    arpHostSyncLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpHostSyncLabel);
    arpHostSyncToggle.setButtonText ("");
    arpHostSyncToggle.setTooltip ("Sync tempo to host BPM");
    addAndMakeVisible (arpHostSyncToggle);

    setupKnob (arpSwingSlider, arpSwingLabel, "SWING", "Arpeggiator swing (0–100%, shuffle feel)");
    arpSwingSlider.setRange (0.0, 1.0, 0.01);
    arpSwingSlider.setValue (0.0);
    arpSwingSlider.textFromValueFunction = [] (double v) { return juce::String (static_cast<int> (v * 100)) + "%"; };

    arpRateLabel.setText ("RATE", juce::dontSendNotification);
    arpRateLabel.setJustificationType (juce::Justification::centred);
    arpRateLabel.setFont (fontHeight (9.0f));
    arpRateLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (arpRateLabel);
    arpRateCombo.addItem ("1/4", 1);
    arpRateCombo.addItem ("1/8", 2);
    arpRateCombo.addItem ("1/16", 3);
    arpRateCombo.setSelectedId (3, juce::dontSendNotification);
    arpRateCombo.setTooltip ("Step rate: 1/4, 1/8 or 1/16 note (relative to BPM)");
    addAndMakeVisible (arpRateCombo);

    arpEnableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "arpEnabled", arpEnableToggle);
    arpModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getValueTreeState(), "arpMode", arpModeCombo);
    arpTempoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "arpTempo", arpTempoSlider);
    arpGateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "arpGate", arpGateSlider);
    arpOctavesAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "arpOctaves", arpOctavesSlider);
    arpHostSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getValueTreeState(), "arpHostSync", arpHostSyncToggle);
    arpSwingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getValueTreeState(), "arpSwing", arpSwingSlider);
    arpRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getValueTreeState(), "arpRate", arpRateCombo);
    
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
    // MIDI Learn: привязка контролов к параметрам (componentID + listener для выбора цели при Learn)
    auto makeLearnable = [this] (juce::Component& c, const juce::String& paramId)
    {
        c.setComponentID (paramId);
        c.addMouseListener (&midiLearnTargetListener, false);
        paramToComponentMap[paramId] = &c;
    };

    // Попап для отображения значений при управлении MIDI-контроллером
    paramPopupLabel.setColour (juce::Label::backgroundColourId, juce::Colour (0xe0202020));
    paramPopupLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    paramPopupLabel.setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    paramPopupLabel.setFont (juce::Font (juce::FontOptions().withHeight (14.0f)));
    paramPopupLabel.setJustificationType (juce::Justification::centred);
    paramPopupLabel.setVisible (false);
    addChildComponent (paramPopupLabel);
    makeLearnable (waveformSelector, "waveform");
    makeLearnable (waveform2Selector, "waveform2");
    makeLearnable (waveform3Selector, "waveform3");
    makeLearnable (osc1RangeSlider, "osc1Footage");
    makeLearnable (osc2RangeSlider, "osc2Footage");
    makeLearnable (osc3RangeSlider, "osc3Footage");
    makeLearnable (osc1SyncToggle, "osc1Sync");
    makeLearnable (osc2MixSlider, "osc2Mix");
    makeLearnable (osc2DetuneSlider, "osc2Detune");
    makeLearnable (osc3MixSlider, "osc3Mix");
    makeLearnable (osc3DetuneSlider, "osc3Detune");
    makeLearnable (tuneSlider, "tune");
    makeLearnable (glideTimeSlider, "glideTime");
    makeLearnable (modMixSlider, "modMix");
    makeLearnable (oscModToggle, "oscModToggle");
    makeLearnable (filterModToggle, "filterModToggle");
    makeLearnable (subOscMixSlider, "subOscMix");
    makeLearnable (amplitudeSlider, "amplitude");
    makeLearnable (attackSlider, "attack");
    makeLearnable (decaySlider, "decay");
    makeLearnable (sustainSlider, "sustain");
    makeLearnable (filterCutoffSlider, "filterCutoff");
    makeLearnable (filterResonanceSlider, "filterResonance");
    makeLearnable (adsrToFilterSlider, "adsrToFilter");
    makeLearnable (loudnessAttackSlider, "loudnessAttack");
    makeLearnable (loudnessDecaySlider, "loudnessDecay");
    makeLearnable (loudnessSustainSlider, "loudnessSustain");
    makeLearnable (masterVolumeSlider, "masterVolume");
    makeLearnable (voiceDetuneSlider, "voiceDetune");
    makeLearnable (pitchBendSlider, "pitchBend");
    makeLearnable (pitchBendRangeSlider, "pitchBendRange");
    makeLearnable (modWheelSlider, "modWheel");
    makeLearnable (unisonToggle, "unison");
    makeLearnable (polyphonicToggle, "polyphonic");
    makeLearnable (arpEnableToggle, "arpEnabled");
    makeLearnable (arpModeCombo, "arpMode");
    makeLearnable (arpTempoSlider, "arpTempo");
    makeLearnable (arpGateSlider, "arpGate");
    makeLearnable (arpOctavesSlider, "arpOctaves");
    makeLearnable (arpHostSyncToggle, "arpHostSync");
    makeLearnable (arpSwingSlider, "arpSwing");
    makeLearnable (arpRateCombo, "arpRate");

    // Слушатель изменений параметров (в т.ч. через MIDI CC) — показ попапа
    for (const auto& pair : paramToComponentMap)
        audioProcessor.getValueTreeState().addParameterListener (pair.first, this);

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
    for (const auto& pair : paramToComponentMap)
        audioProcessor.getValueTreeState().removeParameterListener (pair.first, this);
    setLookAndFeel (nullptr);  // Release before destroying HardwareLookAndFeel
    stopTimer();
    audioProcessor.getMidiKeyboardState().removeListener (this);
    if (audioProcessor.getMidiLearnMode())
        audioProcessor.setMidiLearnMode (false);
}

//==============================================================================
void ModularSynthAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float newValue)
{
    auto it = paramToComponentMap.find (parameterID);
    if (it == paramToComponentMap.end()) return;

    juce::Component* target = it->second;
    auto* param = audioProcessor.getValueTreeState().getParameter (parameterID);
    if (param == nullptr) return;

    juce::String text = param->getCurrentValueAsText();
    if (parameterID == "modWheel")
    {
        // Mod Wheel: 0–127 (как у всех синтезаторов)
        text = juce::String (juce::jlimit (0, 127, static_cast<int> (std::round (newValue * 127.0f))));
    }
    else if (parameterID == "pitchBend")
    {
        // Pitch Bend: вверху 127, центр 0, внизу -127
        float bend = 0.0f;
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            bend = ranged->convertFrom0to1 (param->getValue());
        else
            bend = newValue * 2.0f - 1.0f;
        int val = juce::jlimit (-127, 127, static_cast<int> (std::round (bend * 127.0f)));
        text = juce::String (val);
    }
    else if (auto* slider = dynamic_cast<juce::Slider*> (target))
    {
        if (slider->textFromValueFunction)
        {
            double val = slider->getValue();
            if (parameterID == "osc1Footage" || parameterID == "osc2Footage" || parameterID == "osc3Footage")
                val = static_cast<double> (juce::jlimit (0, 4, static_cast<int> (std::round (param->getValue() * 4.0f))));
            text = slider->getTextFromValue (val);
        }
    }
    else if (auto* toggle = dynamic_cast<juce::ToggleButton*> (target))
        text = newValue >= 0.5f ? "On" : "Off";
    else if (auto* combo = dynamic_cast<juce::ComboBox*> (target))
        text = combo->getText();

    juce::MessageManager::callAsync ([this, target, text]()
    {
        if (target != nullptr && target->isShowing())
            showParamPopup (target, text);
    });
}

void ModularSynthAudioProcessorEditor::refreshPresetCombo()
{
    presetComboBox.clear (juce::dontSendNotification);
    presetComboBox.addItem ("Init", 1);
    presetComboBox.addItem ("Bass", 2);
    presetComboBox.addItem ("Lead", 3);
    presetComboBox.addItem ("Pad", 4);
    presetComboBox.addItem ("Pluck", 5);
    presetComboBox.addItem ("Strings", 6);
    presetComboBox.addItem ("Brass", 7);
    presetComboBox.addItem ("Organ", 8);
    presetComboBox.addItem ("Synth Bass 2", 9);
    presetComboBox.addItem ("Dark Pad", 10);
    presetComboBox.addItem ("Bell", 11);
    presetComboBox.addItem ("PWM Lead", 12);
    presetComboBox.addItem ("Sub Boom", 13);
    presetComboBox.addItem ("Arp Pluck", 14);
    for (int i = 0; i < audioProcessor.getNumUserPresets(); ++i)
        presetComboBox.addItem (audioProcessor.getUserPresetName (i), 15 + i);
    int sel = audioProcessor.getSelectedPresetId();
    presetComboBox.setSelectedId (sel > 0 ? sel : 1, juce::dontSendNotification);
}

void ModularSynthAudioProcessorEditor::showParamPopup (juce::Component* target, const juce::String& text)
{
    if (target == nullptr || ! target->isShowing()) return;

    paramPopupLabel.setText (text, juce::dontSendNotification);
    juce::GlyphArrangement ga;
    ga.addLineOfText (paramPopupLabel.getFont(), text, 0.0f, 0.0f);
    int textW = static_cast<int> (std::ceil (ga.getBoundingBox (0, -1, true).getWidth())) + 16;
    paramPopupLabel.setSize (juce::jmax (50, textW), 26);

    auto area = getLocalArea (target, target->getLocalBounds());
    int x = area.getCentreX() - paramPopupLabel.getWidth() / 2;
    int y = area.getY() - paramPopupLabel.getHeight() - 4;
    x = juce::jlimit (4, getWidth() - paramPopupLabel.getWidth() - 4, x);
    y = juce::jmax (4, y);

    paramPopupLabel.setBounds (x, y, paramPopupLabel.getWidth(), paramPopupLabel.getHeight());
    paramPopupLabel.setVisible (true);
    paramPopupLabel.toFront (false);
    popupShowTimeMs = juce::Time::getMillisecondCounter();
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
    // Скрыть попап MIDI-параметра после паузы
    if (paramPopupLabel.isVisible() && popupShowTimeMs > 0)
    {
        auto elapsed = juce::Time::getMillisecondCounter() - popupShowTimeMs;
        if (elapsed >= kParamPopupDurationMs)
        {
            paramPopupLabel.setVisible (false);
            popupShowTimeMs = 0;
        }
    }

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
    
    // Синхронизация комбобокса пресетов с текущим выбором (на случай смены хостом)
    int sel = audioProcessor.getSelectedPresetId();
    if (presetComboBox.getSelectedId() != sel)
        presetComboBox.setSelectedId (sel > 0 ? sel : 1, juce::dontSendNotification);
    
    // Обновление LevelMeter (передаём стерео уровни из процессора)
    float l, r, pL, pR;
    int ov;
    audioProcessor.getMeterLevels (&l, &r, &pL, &pR, &ov);
    levelMeter.setLevels (l, r);
    levelMeter.setPeakHold (pL, pR);
    levelMeter.setOverloadCount (ov);

    // Область LevelMeter + Output для repaint
    const int woodStripWidth = 16;
    int kh = juce::jlimit (120, 250, static_cast<int> (getHeight() * 0.18f));
    const int scopeH = 56;
    int ktop = getHeight() - kh;
    int ctop = 72;
    int cheight = juce::jmax (60, ktop - scopeH - 35 - ctop);
    const int outputStripW = 215;
    auto meterOutputRect = juce::Rectangle<int> (getWidth() - woodStripWidth - outputStripW, ctop, outputStripW, cheight);
    repaint (meterOutputRect);
    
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

    // Резервируем полосу OUTPUT + LevelMeter (215 px) справа
    const int masterStripWidth = 215;
    bounds.removeFromRight (masterStripWidth);
    bounds.removeFromRight (blockSpacing);

    int availableWidth = bounds.getWidth();

    const float synthBlockMaxWidthRatio = 0.28f;
    // CONTROLLERS того же размера, что и OSCILLATOR BANK: одна ширина (oscBlockWidth)
    const float oscBlockWidthRatio = 0.20f;
    int oscBlockWidth = juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * oscBlockWidthRatio));
    oscBlockWidth = juce::jmin (oscBlockWidth, juce::jmax (0, bounds.getWidth() - minCtrl * 4));

    // Левая колонка CONTROLLERS — та же ширина и высота, что и блок OSCILLATOR BANK
    auto leftCol = bounds.removeFromLeft (oscBlockWidth);
    bounds.removeFromLeft (blockSpacing);
    int controllersBlockHeight = leftCol.getHeight();
    auto controllersBlockPaint = leftCol.removeFromTop (controllersBlockHeight);
    drawHardwarePanel (g, controllersBlockPaint.toFloat().reduced (1));

    // Центр: блок OSC CONTROL (OSCILLATOR BANK)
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
    // Блок ARPEGGIATOR — справа от MODIFIER
    const int arpBlockWidth = juce::jmax (minCtrl * 4, 120);
    juce::Rectangle<int> arpBlock;
    if (bounds.getWidth() > arpBlockWidth)
    {
        arpBlock = bounds.removeFromRight (arpBlockWidth);
        bounds.removeFromRight (blockSpacing);
        drawHardwarePanel (g, arpBlock.toFloat().reduced (1));
    }
    // Блок SYNTH (MODIFIER) — оставшаяся ширина центра
    int synthBlockWidth = juce::jmin (bounds.getWidth(), juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * synthBlockMaxWidthRatio)));
    auto synthBlock = bounds.removeFromLeft (synthBlockWidth);

    // Центр: блок MODIFIER
    drawHardwarePanel (g, synthBlock.toFloat().reduced (1));

    // OUTPUT section — LevelMeter + панель справа; высота как у ARPEGGIATOR
    const int outputStripWidth = 215;
    const int meterWidth = 62;
    int keyboardTop = totalHeight - keyboardHeight;
    int contentTop = 72;
    int outputSectionHeight = keyboardTop - scopeHeight - 35 - contentTop;
    int outputStripX = getWidth() - woodStripWidth - outputStripWidth;
    auto rightStrip = juce::Rectangle<int> (outputStripX, contentTop,
                                            outputStripWidth, juce::jmax (60, outputSectionHeight)).reduced (4, 0);
    auto meterArea = rightStrip.removeFromLeft (meterWidth);
    drawHardwarePanel (g, meterArea.toFloat().reduced (1), 4.0f);
    auto outputArea = rightStrip.reduced (6, 0);
    drawHardwarePanel (g, outputArea.toFloat().reduced (1), 5.0f);
    
    // Осциллограф: полоса над клавиатурой (ширина = ровно по клавишам, без пустого места справа)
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
    x += btnW + m;
    int learnBtnW = juce::jlimit (72, titleArea.getRight() - x - m, 88);
    midiLearnButton.setBounds (x, 4, learnBtnW, th - 8);
    x += learnBtnW + m;
    midiLearnLabel.setBounds (x, 2, titleArea.getRight() - x - m, th - 4);
    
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

    // Резервируем полосу OUTPUT + LevelMeter (215 px) справа
    const int outputStripWidth = 215;
    bounds.removeFromRight (outputStripWidth);
    bounds.removeFromRight (blockSpacing);

    // Адаптивные размеры от размера окна (пропорциональное масштабирование)
    int availableWidth = bounds.getWidth();
    int headerH = sectionHeaderHeight (scale);

    const float synthBlockMaxWidthRatio = 0.28f;
    // CONTROLLERS того же размера, что и OSCILLATOR BANK
    const float oscBlockWidthRatio = 0.20f;
    int oscBlockWidth = juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * oscBlockWidthRatio));
    oscBlockWidth = juce::jmin (oscBlockWidth, juce::jmax (0, bounds.getWidth() - minCtrl * 4));

    auto leftCol = bounds.removeFromLeft (oscBlockWidth);
    bounds.removeFromLeft (blockSpacing);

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
    // Arpeggiator block — справа от MODIFIER
    const int arpBlockWidth = juce::jmax (minCtrl * 4, 120);
    juce::Rectangle<int> arpBlock;
    if (bounds.getWidth() > arpBlockWidth)
    {
        arpBlock = bounds.removeFromRight (arpBlockWidth);
        bounds.removeFromRight (blockSpacing);
    }
    int synthBlockWidth = juce::jmin (bounds.getWidth(), juce::jmax (minCtrl * 5, static_cast<int> (availableWidth * synthBlockMaxWidthRatio)));
    auto synthBlock = bounds.removeFromLeft (synthBlockWidth);

    // CONTROLLERS block: TUNE, GLIDE, MOD MIX — ручки друг под другом; внизу OSC MOD и FILTER MOD в одну строку
    int controllersBlockHeight = leftCol.getHeight();
    auto controllersBlock = leftCol.removeFromTop (controllersBlockHeight);
    placeSectionHeader (controllersBlock, controllersSectionLabel, headerH);
    controllersBlock.reduce (5, 5);
    int ctrlX = controllersBlock.getX();
    int ctrlW = controllersBlock.getWidth();
    int ctrlContentH = controllersBlock.getHeight();
    const int buttonsRowH = juce::jmax (50, ctrlContentH / 5);  // нижняя строка под кнопки
    int knobsAreaH = ctrlContentH - buttonsRowH;
    int knobRowH = knobsAreaH / 3;  // три ручки: TUNE, GLIDE, MOD MIX
    int ctrlLblH = juce::jmin (16, knobRowH / 4);
    // Ручки друг под другом: TUNE, GLIDE, MOD MIX
    auto rowTune  = juce::Rectangle<int> (ctrlX, controllersBlock.getY(), ctrlW, knobRowH);
    auto rowGlide = juce::Rectangle<int> (ctrlX, controllersBlock.getY() + knobRowH, ctrlW, knobRowH);
    auto rowMod   = juce::Rectangle<int> (ctrlX, controllersBlock.getY() + 2 * knobRowH, ctrlW, knobRowH);
    placeKnobSlot (rowTune, tuneLabel, tuneSlider, ctrlLblH);
    placeKnobSlot (rowGlide, glideTimeLabel, glideTimeSlider, ctrlLblH);
    placeKnobSlot (rowMod, modMixLabel, modMixSlider, ctrlLblH);
    // Внизу: OSC MOD и FILTER MOD в одну строку; размер кнопок как UNISON (28×28), надписи только над кнопками
    int btnRowY = controllersBlock.getY() + 3 * knobRowH;
    int btnColW = ctrlW / 2;
    int btnLblH = juce::jmin (14, buttonsRowH / 4);  // как outLh у UNISON
    const int ctrlToggleSz = 28;  // как UNISON
    auto slotOscMod   = juce::Rectangle<int> (ctrlX, btnRowY, btnColW, buttonsRowH);
    auto slotFilterMod = juce::Rectangle<int> (ctrlX + btnColW, btnRowY, btnColW, buttonsRowH);
    oscModLabel.setBounds (slotOscMod.removeFromTop (btnLblH));
    filterModLabel.setBounds (slotFilterMod.removeFromTop (btnLblH));
    int oscBtnSz = juce::jmin (ctrlToggleSz, slotOscMod.getWidth() - 6, slotOscMod.getHeight() - 4);
    int filterBtnSz = juce::jmin (ctrlToggleSz, slotFilterMod.getWidth() - 6, slotFilterMod.getHeight() - 4);
    oscModToggle.setBounds (slotOscMod.getX() + (slotOscMod.getWidth() - oscBtnSz) / 2,
                            slotOscMod.getY() + (slotOscMod.getHeight() - oscBtnSz) / 2, oscBtnSz, oscBtnSz);
    filterModToggle.setBounds (slotFilterMod.getX() + (slotFilterMod.getWidth() - filterBtnSz) / 2,
                               slotFilterMod.getY() + (slotFilterMod.getHeight() - filterBtnSz) / 2, filterBtnSz, filterBtnSz);

    leftCol.removeFromTop (blockSpacing);

    // Блок OSC CONTROL (OSCILLATOR BANK): содержимое по центру панели (отступы слева и справа равны)
    if (oscBlock.getWidth() > 0 && oscBlock.getHeight() > 0)
    {
        const int oscPanelX = oscBlock.getX();
        const int oscPanelW = oscBlock.getWidth();
        const int oscHeaderH = 24;
        auto oscHeaderRow = oscBlock.removeFromTop (oscHeaderH);
        const int oscSectionCentreX = oscPanelX + oscPanelW / 2;
        const int oscHeaderLabelW = juce::jmin (180, oscPanelW);
        oscControlSectionLabel.setBounds (oscSectionCentreX - oscHeaderLabelW / 2, oscHeaderRow.getY(), oscHeaderLabelW, oscHeaderRow.getHeight());
        oscBlock.reduce (6, 6);
        constexpr int oscRowCount = 3;
        int oscRowH = juce::jmax (50, oscBlock.getHeight() / oscRowCount);
        const int oscMaxContentW = 210;
        const int oscRowContentW = juce::jmin (oscPanelW - 12, oscMaxContentW);
        const int oscFreeW = oscPanelW - oscRowContentW;
        const int oscShiftRight = 6;
        const int oscRowContentLeft = oscPanelX + (oscFreeW - oscFreeW / 2) + oscShiftRight;
        const int oscSlotW = oscRowContentW / 3;
        int oscLblH = 16;

        // Row 1 — OSCILLATOR - 1: RANGE, WAVEFORM, SYNC (по центру)
        auto r1 = oscBlock.removeFromTop (juce::jmin (oscRowH, oscBlock.getHeight()));
        auto labelRow1 = r1.removeFromTop (oscLblH);
        osc1RowLabel.setBounds (oscRowContentLeft, labelRow1.getY(), oscRowContentW, labelRow1.getHeight());
        int lh = juce::jmin (14, r1.getHeight() / 4);
        placeKnobSlot (r1.withWidth (oscSlotW).withX (oscRowContentLeft), osc1RangeLabel, osc1RangeSlider, lh);
        placeSlot (r1.withWidth (oscSlotW).withX (oscRowContentLeft + oscSlotW), waveformLabel, waveformSelector, lh);
        auto syncSlot = juce::Rectangle<int> (oscRowContentLeft + 2 * oscSlotW, r1.getY(), oscSlotW, r1.getHeight());
        osc1SyncLabel.setBounds (syncSlot.removeFromTop (lh));
        auto toggleArea = syncSlot.reduced (8, 4);
        int toggleSide = juce::jmin (32, toggleArea.getWidth(), toggleArea.getHeight());
        osc1SyncToggle.setBounds (toggleArea.getX() + (toggleArea.getWidth() - toggleSide) / 2,
                                  toggleArea.getY() + (toggleArea.getHeight() - toggleSide) / 2,
                                  toggleSide, toggleSide);

        // Row 2 — OSCILLATOR - 2
        auto r2 = oscBlock.removeFromTop (juce::jmin (oscRowH, oscBlock.getHeight()));
        auto labelRow2 = r2.removeFromTop (oscLblH);
        osc2RowLabel.setBounds (oscRowContentLeft, labelRow2.getY(), oscRowContentW, labelRow2.getHeight());
        lh = juce::jmin (14, r2.getHeight() / 4);
        placeKnobSlot (r2.withWidth (oscSlotW).withX (oscRowContentLeft), osc2RangeLabel, osc2RangeSlider, lh);
        placeSlot (r2.withWidth (oscSlotW).withX (oscRowContentLeft + oscSlotW), waveform2Label, waveform2Selector, lh);
        placeKnobSlot (r2.withWidth (oscSlotW).withX (oscRowContentLeft + 2 * oscSlotW), osc2DetuneLabel, osc2DetuneSlider, lh);

        // Row 3 — OSCILLATOR - 3
        auto r3 = oscBlock.removeFromTop (juce::jmin (oscRowH, oscBlock.getHeight()));
        auto labelRow3 = r3.removeFromTop (oscLblH);
        osc3RowLabel.setBounds (oscRowContentLeft, labelRow3.getY(), oscRowContentW, labelRow3.getHeight());
        lh = juce::jmin (14, r3.getHeight() / 4);
        placeKnobSlot (r3.withWidth (oscSlotW).withX (oscRowContentLeft), osc3RangeLabel, osc3RangeSlider, lh);
        placeSlot (r3.withWidth (oscSlotW).withX (oscRowContentLeft + oscSlotW), waveform3Label, waveform3Selector, lh);
        placeKnobSlot (r3.withWidth (oscSlotW).withX (oscRowContentLeft + 2 * oscSlotW), osc3DetuneLabel, osc3DetuneSlider, lh);
    }

    // Блок MIXER (Minimoog-style: уже OSC — только вертикальные регуляторы): надписи и ручки по центру панели (отступы слева и справа равны)
    if (mixerBlock.getWidth() > 0 && mixerBlock.getHeight() > 0)
    {
        const int mixerPanelX = mixerBlock.getX();
        const int mixerPanelW = mixerBlock.getWidth();
        const int mixerHeaderH = 24;
        auto headerRow = mixerBlock.removeFromTop (mixerHeaderH);
        const int mixerSectionCentreX = mixerPanelX + mixerPanelW / 2;
        const int headerLabelW = juce::jmin (100, mixerPanelW);
        const int mixerLabelShiftRight = 8;
        mixerSectionLabel.setBounds (mixerSectionCentreX - headerLabelW / 2 + mixerLabelShiftRight, headerRow.getY(), headerLabelW, headerRow.getHeight());
        mixerBlock.reduce (6, 6);
        const int mixerMaxContentW = 80;
        const int mixerContentW = juce::jmin (mixerPanelW - 12, mixerMaxContentW);
        const int mixerFreeW = mixerPanelW - mixerContentW;
        const int mixerShiftRight = 6;
        const int mixerSlotLeft = mixerPanelX + (mixerFreeW - mixerFreeW / 2) + mixerShiftRight;
        int mixerRowH = juce::jmax (40, mixerBlock.getHeight() / 4);
        int lh = juce::jmin (14, mixerRowH / 4);
        auto mixRow1 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (juce::Rectangle<int> (mixerSlotLeft, mixRow1.getY(), mixerContentW, mixRow1.getHeight()), osc2MixLabel, osc2MixSlider, lh);
        auto mixRow2 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (juce::Rectangle<int> (mixerSlotLeft, mixRow2.getY(), mixerContentW, mixRow2.getHeight()), osc3MixLabel, osc3MixSlider, lh);
        auto mixRow3 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (juce::Rectangle<int> (mixerSlotLeft, mixRow3.getY(), mixerContentW, mixRow3.getHeight()), subOscMixLabel, subOscMixSlider, lh);
        auto mixRow4 = mixerBlock.removeFromTop (juce::jmin (mixerRowH, mixerBlock.getHeight()));
        placeKnobSlot (juce::Rectangle<int> (mixerSlotLeft, mixRow4.getY(), mixerContentW, mixRow4.getHeight()), amplitudeLabel, amplitudeSlider, lh);
    }

    // SYNTH block (MODIFIER): заголовок и содержимое FILTER + LOUDNESS COUNTER; контент сдвинут вправо
    const int synthContentShiftRight = 10;
    synthBlock = synthBlock.withTrimmedLeft (synthContentShiftRight);
    auto synthHeaderRow = synthBlock.removeFromTop (headerH);
    const int synthSectionCentreX = synthHeaderRow.getX() + synthHeaderRow.getWidth() / 2;
    const int synthHeaderLabelW = juce::jmin (220, synthHeaderRow.getWidth());
    synthSectionLabel.setBounds (synthSectionCentreX - synthHeaderLabelW / 2, synthHeaderRow.getY(), synthHeaderLabelW, synthHeaderRow.getHeight());
    synthBlock.reduce (10, 10);
    
    const int minRowH = 34;
    const int blockHeaderH = 20;
    const int minRowsTotal = blockHeaderH + minRowH * 3 + blockHeaderH + minRowH + 30;
    int envelopeDisplayHeight = juce::jmax (42, synthBlock.getHeight() / 7);
    envelopeDisplayHeight = juce::jmin (envelopeDisplayHeight, 56, juce::jmax (0, synthBlock.getHeight() - minRowsTotal));
    auto envelopeDisplayArea = synthBlock.removeFromBottom (envelopeDisplayHeight);
    const int envelopeDisplayMaxW = 220;
    int envelopeDisplayW = juce::jmin (envelopeDisplayArea.getWidth(), envelopeDisplayMaxW);
    int envelopeDisplayX = envelopeDisplayArea.getX() + (envelopeDisplayArea.getWidth() - envelopeDisplayW) / 2;
    envelopeDisplayArea = juce::Rectangle<int> (envelopeDisplayX, envelopeDisplayArea.getY(), envelopeDisplayW, envelopeDisplayArea.getHeight());
    envelopeDisplayArea.reduce (5, 5);

    int restH = synthBlock.getHeight();
    int synthRowHeight = juce::jmax (minRowH, (restH - blockHeaderH * 2 - 10) / 3);
    const int synthMaxRowContentW = 270;
    const int synthRowContentW = juce::jmin (synthBlock.getWidth(), synthMaxRowContentW);
    int synthItemWidth = synthRowContentW / 3;
    synthItemWidth = juce::jlimit (36, 90, synthItemWidth);

    auto placeSynthCell = [&] (juce::Rectangle<int>& row, int cellWidth, juce::Label& lbl, juce::Component& ctrl) {
        auto cell = row.removeFromLeft (cellWidth);
        int lh = juce::jmin (18, cell.getHeight() / 4);
        lbl.setBounds (cell.removeFromTop (lh));
        int knobSize = juce::jmin (kStandardKnobSize, cell.getWidth() - 2 * kKnobPadding, juce::jmax (0, cell.getHeight() - 2 * kKnobPadding));
        if (knobSize > 0) {
            int totalSize = knobSize + 2 * kKnobPadding;
            int x = cell.getX() + (cell.getWidth() - totalSize) / 2;
            int y = cell.getY() + (cell.getHeight() - totalSize) / 2;
            ctrl.setBounds (x, y, totalSize, totalSize);
        }
    };

    // FILTER block: заголовок и три колонки по центру (равные отступы слева и справа)
    auto filterHeaderRow = synthBlock.removeFromTop (blockHeaderH);
    const int filterBlockCentreX = filterHeaderRow.getX() + filterHeaderRow.getWidth() / 2;
    filterBlockLabel.setBounds (filterBlockCentreX - 60, filterHeaderRow.getY(), 120, filterHeaderRow.getHeight());
    auto filterRow1 = synthBlock.removeFromTop (juce::jmin (synthRowHeight, synthBlock.getHeight()));
    int w1 = synthItemWidth;
    int filterRow1ContentW = synthRowContentW;
    int filterRow1Left = filterRow1.getX() + (filterRow1.getWidth() - filterRow1ContentW) / 2;
    auto filterRow1Centered = juce::Rectangle<int> (filterRow1Left, filterRow1.getY(), filterRow1ContentW, filterRow1.getHeight());
    placeSynthCell (filterRow1Centered, w1, filterCutoffLabel, filterCutoffSlider);
    placeSynthCell (filterRow1Centered, w1, filterResonanceLabel, filterResonanceSlider);
    placeSynthCell (filterRow1Centered, w1, adsrToFilterLabel, adsrToFilterSlider);
    auto filterRow2 = synthBlock.removeFromTop (juce::jmin (synthRowHeight, synthBlock.getHeight()));
    int w2 = synthItemWidth;
    int filterRow2ContentW = synthRowContentW;
    int filterRow2Left = filterRow2.getX() + (filterRow2.getWidth() - filterRow2ContentW) / 2;
    auto filterRow2Centered = juce::Rectangle<int> (filterRow2Left, filterRow2.getY(), filterRow2ContentW, filterRow2.getHeight());
    placeSynthCell (filterRow2Centered, w2, attackLabel, attackSlider);
    placeSynthCell (filterRow2Centered, w2, decayLabel, decaySlider);
    placeSynthCell (filterRow2Centered, w2, sustainLabel, sustainSlider);

    synthBlock.removeFromTop (6);

    // LOUDNESS COUNTER block: заголовок и три колонки по центру (равные отступы)
    auto loudnessHeaderRow = synthBlock.removeFromTop (blockHeaderH);
    const int loudnessBlockCentreX = loudnessHeaderRow.getX() + loudnessHeaderRow.getWidth() / 2;
    loudnessBlockLabel.setBounds (loudnessBlockCentreX - 70, loudnessHeaderRow.getY(), 140, loudnessHeaderRow.getHeight());
    auto loudnessRow = synthBlock.removeFromTop (juce::jmin (synthRowHeight, synthBlock.getHeight()));
    int w3 = synthItemWidth;
    int loudnessRowContentW = synthRowContentW;
    int loudnessRowLeft = loudnessRow.getX() + (loudnessRow.getWidth() - loudnessRowContentW) / 2;
    auto loudnessRowCentered = juce::Rectangle<int> (loudnessRowLeft, loudnessRow.getY(), loudnessRowContentW, loudnessRow.getHeight());
    placeSynthCell (loudnessRowCentered, w3, loudnessAttackLabel, loudnessAttackSlider);
    placeSynthCell (loudnessRowCentered, w3, loudnessDecayLabel, loudnessDecaySlider);
    placeSynthCell (loudnessRowCentered, w3, loudnessSustainLabel, loudnessSustainSlider);

    envelopeDisplay.setBounds (envelopeDisplayArea);

    // ARPEGGIATOR block (right of MODIFIER) — ручки по две в ряд
    if (arpBlock.getWidth() > 0 && arpBlock.getHeight() > 0)
    {
        arpBlock.reduce (6, 6);
        const int arpHeaderH = 22;
        auto arpHeaderRow = arpBlock.removeFromTop (arpHeaderH);
        const int arpCentreX = arpBlock.getX() + arpBlock.getWidth() / 2;
        const int arpLabelW = juce::jmin (120, arpBlock.getWidth());
        arpeggiatorSectionLabel.setBounds (arpCentreX - arpLabelW / 2, arpHeaderRow.getY(), arpLabelW, arpHeaderRow.getHeight());
        int arpRowH = juce::jmax (36, (arpBlock.getHeight() - 8) / 6);
        int arpLblH = juce::jmin (12, arpRowH / 4);
        const int arpColW = (arpBlock.getWidth() - 4) / 2;
        const int arpGap = 4;

        auto arpRow1 = arpBlock.removeFromTop (arpRowH);
        arpEnableLabel.setBounds (arpRow1.removeFromTop (arpLblH));
        int arpTogSz = juce::jmin (28, arpRow1.getWidth() - 6, arpRow1.getHeight() - 4);
        arpEnableToggle.setBounds (arpRow1.getX() + (arpRow1.getWidth() - arpTogSz) / 2,
                                   arpRow1.getY() + (arpRow1.getHeight() - arpTogSz) / 2, arpTogSz, arpTogSz);

        auto arpRow2 = arpBlock.removeFromTop (arpRowH);
        arpModeLabel.setBounds (arpRow2.getX(), arpRow2.getY(), arpRow2.getWidth(), arpLblH);
        arpModeCombo.setBounds (arpRow2.getX(), arpRow2.getY() + arpLblH, arpRow2.getWidth(), juce::jmin (22, arpRow2.getHeight() - arpLblH - 2));

        // Ряд: TEMPO | GATE
        auto arpRowKnobs1 = arpBlock.removeFromTop (arpRowH);
        placeKnobSlot (arpRowKnobs1.removeFromLeft (arpColW), arpTempoLabel, arpTempoSlider, arpLblH);
        arpRowKnobs1.removeFromLeft (arpGap);
        placeKnobSlot (arpRowKnobs1, arpGateLabel, arpGateSlider, arpLblH);

        // Ряд: OCTAVES | SWING
        auto arpRowKnobs2 = arpBlock.removeFromTop (arpRowH);
        placeKnobSlot (arpRowKnobs2.removeFromLeft (arpColW), arpOctavesLabel, arpOctavesSlider, arpLblH);
        arpRowKnobs2.removeFromLeft (arpGap);
        placeKnobSlot (arpRowKnobs2, arpSwingLabel, arpSwingSlider, arpLblH);

        // Ряд: RATE | HOST SYNC
        auto arpRowRateSync = arpBlock.removeFromTop (arpRowH);
        arpRateLabel.setBounds (arpRowRateSync.getX(), arpRowRateSync.getY(), arpColW, arpLblH);
        arpRateCombo.setBounds (arpRowRateSync.getX(), arpRowRateSync.getY() + arpLblH, arpColW, juce::jmin (22, arpRowRateSync.getHeight() - arpLblH - 2));
        arpRowRateSync.removeFromLeft (arpColW + arpGap);
        arpHostSyncLabel.setBounds (arpRowRateSync.removeFromTop (arpLblH));
        int arpSyncSz = juce::jmin (28, arpRowRateSync.getWidth() - 6, arpRowRateSync.getHeight() - 4);
        arpHostSyncToggle.setBounds (arpRowRateSync.getX() + (arpRowRateSync.getWidth() - arpSyncSz) / 2,
                                     arpRowRateSync.getY() + (arpRowRateSync.getHeight() - arpSyncSz) / 2, arpSyncSz, arpSyncSz);
    }

    // OUTPUT section (right side): LevelMeter + VOLUME, UNISON, A-440 — высота как у ARPEGGIATOR
    int contentTop = 72;
    int outputSectionHeight = keyboardTop - scopeHeight - 35 - contentTop;
    const int meterWidth = 62;
    int outputStripX = getWidth() - woodStripWidth - outputStripWidth;
    auto rightStrip = juce::Rectangle<int> (outputStripX, contentTop,
                                            outputStripWidth, juce::jmax (60, outputSectionHeight)).reduced (4, 0);
    auto meterArea = rightStrip.removeFromLeft (meterWidth).reduced (4, 4);
    levelMeter.setBounds (meterArea);

    auto outputBlock = rightStrip.reduced (6, 0);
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
    
    // Row 2: A-440 (кнопка с надписью на ней; надпись над панелью убрана)
    auto outRow2 = outputBlock.removeFromTop (outRowH);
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

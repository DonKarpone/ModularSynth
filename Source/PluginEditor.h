/*
  ==============================================================================

    PluginEditor.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <map>
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "EnvelopeDisplay.h"
#include "WaveformSelector.h"
#include "HardwareLookAndFeel.h"
#include "LevelMeter.h"

//==============================================================================
/**
    Audio processor editor class for ModularSynth.
    
    This editor provides a canvas for the modular synthesizer UI.
    Currently displays an empty canvas that will be extended with
    module controls and visualizations.
    
    Architecture: View layer - completely separated from DSP engine.
*/
class ModularSynthAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                           public juce::MidiKeyboardStateListener,
                                           public juce::Timer,
                                           public juce::AudioProcessorValueTreeState::Listener
{
public:
    ModularSynthAudioProcessorEditor (ModularSynthAudioProcessor&);
    ~ModularSynthAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    //==============================================================================
    // MidiKeyboardStateListener callbacks
    void handleNoteOn (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity) override;
    
    //==============================================================================
    // Timer callback for parameter synchronization
    void timerCallback() override;

    //==============================================================================
    // AudioProcessorValueTreeState::Listener — показ попапа при изменении через MIDI
    void parameterChanged (const juce::String& parameterID, float newValue) override;

private:
    void showParamPopup (juce::Component* target, const juce::String& text);
    void refreshPresetCombo();

    //==============================================================================
    ModularSynthAudioProcessor& audioProcessor;
    std::unique_ptr<HardwareLookAndFeel> hardwareLookAndFeel;

    // UI components
    WaveformSelector waveformSelector;
    WaveformSelector waveform2Selector;
    WaveformSelector waveform3Selector;
    juce::Slider osc1RangeSlider;
    juce::ToggleButton osc1SyncToggle;
    juce::Slider osc2RangeSlider;
    juce::Slider osc3RangeSlider;
    juce::Slider osc2MixSlider;
    juce::Slider osc3MixSlider;
    juce::Slider osc3DetuneSlider;
    juce::Slider osc2DetuneSlider;
    juce::Slider tuneSlider;
    juce::Slider glideTimeSlider;
    juce::Slider modMixSlider;
    juce::Slider subOscMixSlider;
    juce::Slider amplitudeSlider;
    juce::Slider attackSlider;
    juce::Slider decaySlider;
    juce::Slider sustainSlider;
    juce::Slider filterCutoffSlider;
    juce::Slider filterResonanceSlider;
    juce::Slider adsrToFilterSlider;
    juce::Slider loudnessAttackSlider;
    juce::Slider loudnessDecaySlider;
    juce::Slider loudnessSustainSlider;
    juce::Slider masterVolumeSlider;
    juce::Slider voiceDetuneSlider;
    juce::Slider pitchBendSlider;
    juce::Slider pitchBendRangeSlider;
    juce::Slider modWheelSlider;
    juce::ToggleButton unisonToggle;
    juce::ToggleButton polyphonicToggle;
    juce::ToggleButton a440Button;
    bool a440Playing = false;

    juce::Label waveformLabel;
    juce::Label waveform2Label;
    juce::Label waveform3Label;
    juce::Label osc1RangeLabel;
    juce::Label osc1SyncLabel;
    juce::Label osc2RangeLabel;
    juce::Label osc3RangeLabel;
    juce::Label osc2MixLabel;
    juce::Label osc3MixLabel;
    juce::Label osc3DetuneLabel;
    juce::Label osc2DetuneLabel;
    juce::Label tuneLabel;
    juce::Label glideTimeLabel;
    juce::Label modMixLabel;
    juce::Label subOscMixLabel;
    juce::Label amplitudeLabel;
    juce::Label attackLabel;
    juce::Label decayLabel;
    juce::Label sustainLabel;
    juce::Label filterCutoffLabel;
    juce::Label filterResonanceLabel;
    juce::Label adsrToFilterLabel;
    juce::Label loudnessAttackLabel;
    juce::Label loudnessDecayLabel;
    juce::Label loudnessSustainLabel;
    juce::Label masterVolumeLabel;
    juce::Label unisonLabel;
    juce::Label a440Label;
    juce::Label voiceDetuneLabel;
    juce::Label polyphonicLabel;
    juce::Label pitchBendLabel;
    juce::Label pitchBendRangeLabel;
    juce::Label modWheelLabel;

    // MIDI Learn (привязка CC к параметрам без DAW)
    juce::ToggleButton midiLearnButton;
    juce::Label midiLearnLabel;
    class MidiLearnTargetListener : public juce::MouseListener
    {
    public:
        ModularSynthAudioProcessor* proc = nullptr;
        void mouseDown (const juce::MouseEvent& e) override;
    };
    MidiLearnTargetListener midiLearnTargetListener;

    // Всплывающий попап при управлении через MIDI-контроллер
    juce::Label paramPopupLabel;
    juce::int64 popupShowTimeMs = 0;
    static constexpr int kParamPopupDurationMs = 1800;
    std::map<juce::String, juce::Component*> paramToComponentMap;

    // Банк пресетов: Init / Bass / Lead / Pad + сохранение/загрузка в файл
    juce::ComboBox presetComboBox;
    juce::Label presetLabel;
    juce::TextButton savePresetButton;
    
    // Envelope display
    EnvelopeDisplay envelopeDisplay;
    
    // Section title labels
    juce::Label synthSectionLabel;
    juce::Label filterBlockLabel;
    juce::Label loudnessBlockLabel;
    juce::Label oscControlSectionLabel;
    juce::Label osc1RowLabel;
    juce::Label osc2RowLabel;
    juce::Label osc3RowLabel;
    juce::Label mixerSectionLabel;  // MIXER — отдельная секция (Osc 2, Osc 3, Noise, Vol)
    juce::Label outputSectionLabel;  // OUTPUT: VOLUME, UNISON, A-440, VOICE DETUNE, POLYPHONIC
    juce::Label controllersSectionLabel;  // CONTROLLERS (Minimoog): TUNE, GLIDE, MOD MIX, toggles
    juce::ToggleButton oscModToggle;      // Oscillator Modulation
    juce::ToggleButton filterModToggle;   // Filter Modulation
    juce::Label oscModLabel;
    juce::Label filterModLabel;

    // Arpeggiator section (right of Modifier)
    juce::Label arpeggiatorSectionLabel;
    juce::ToggleButton arpEnableToggle;
    juce::Label arpEnableLabel;
    juce::ComboBox arpModeCombo;
    juce::Label arpModeLabel;
    juce::Slider arpTempoSlider;
    juce::Label arpTempoLabel;
    juce::Slider arpGateSlider;
    juce::Label arpGateLabel;
    juce::Slider arpOctavesSlider;
    juce::Label arpOctavesLabel;
    juce::ToggleButton arpHostSyncToggle;
    juce::Label arpHostSyncLabel;
    juce::ComboBox arpRateCombo;
    juce::Label arpRateLabel;
    juce::Slider arpSwingSlider;
    juce::Label arpSwingLabel;

    LevelMeter levelMeter;

    // Virtual MIDI keyboard
    std::unique_ptr<juce::MidiKeyboardComponent> midiKeyboard;
    
    // Parameter attachments (thread-safe connection between UI and DSP)
    // Waveform selectors use callbacks, no attachment needed
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> osc2MixAttachment;
    // RANGE (32′–2′) synced manually to osc1Footage, osc2Footage, osc3Footage
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> osc3MixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> osc3DetuneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> osc2DetuneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc1SyncAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tuneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> glideTimeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modMixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> oscModToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> filterModToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> subOscMixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amplitudeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sustainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterCutoffAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterResonanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> adsrToFilterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loudnessAttackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loudnessDecayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loudnessSustainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchBendAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchBendRangeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modWheelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterVolumeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> unisonAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> voiceDetuneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> polyphonicAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> arpEnableAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arpModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> arpTempoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> arpGateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> arpOctavesAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> arpHostSyncAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> arpSwingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arpRateAttachment;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModularSynthAudioProcessorEditor)
};

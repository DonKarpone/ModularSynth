/*
  ==============================================================================

    PluginProcessor.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <atomic>
#include <array>
#include <map>
#include <vector>
#include <JuceHeader.h>
#include "VoiceManager.h"
#include "LowPassFilter.h"
#include "LFO.h"
#include "Arpeggiator.h"

//==============================================================================
/**
    Audio processor class for ModularSynth.
    
    This processor currently acts as a pass-through (or silence) for audio.
    It's designed to be extended with DSP synthesis engine.
    
    Key principles:
    - Thread-safe separation between Model (DSP) and View (UI)
    - No memory allocations in audio thread
    - High-quality DSP algorithms (anti-aliasing, double precision where needed)
*/
class ModularSynthAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    ModularSynthAudioProcessor();
    ~ModularSynthAudioProcessor() override;
    
    //==============================================================================
    /** Get the value tree state for parameter access. */
    juce::AudioProcessorValueTreeState& getValueTreeState() { return parameters; }
    
    /** Get MIDI keyboard state for virtual keyboard. */
    juce::MidiKeyboardState& getMidiKeyboardState() { return midiKeyboardState; }

    /** Возвращает все ID параметров для пункта «Сброс к умолчанию». */
    juce::StringArray getParameterIdsForReset() const;

    /** Пиковый уровень выхода (0..1) для индикатора уровня. */
    float getOutputLevel() const { return outputLevel.load(); }

    /** Стерео метрики для LevelMeter. Вызывать только из message thread. */
    void getMeterLevels (float* outL, float* outR, float* outPeakL, float* outPeakR, int* outOverload) const;

    /** Индекс текущего пресета (0=Init … 13=Arp Pluck). Для пользовательских — см. getSelectedPresetId. */
    int getCurrentProgramIndex() const { return currentProgram; }
    /** ID выбранного в комбо: 1–14 = встроенные, 15+ = пользовательские (index = id - 15). */
    int getSelectedPresetId() const { return selectedPresetId; }
    void setSelectedPresetId (int id) { selectedPresetId = id; }
    /** Пользовательские пресеты */
    int getNumUserPresets() const;
    juce::String getUserPresetName (int index) const;
    void addUserPreset (const juce::String& name, const juce::MemoryBlock& state);
    void replaceUserPreset (int index, const juce::MemoryBlock& state);
    void loadUserPreset (int index);
    /** Только параметры + MIDI Learn (для сохранения пресета, без списка userPresets). */
    void getPresetState (juce::MemoryBlock& dest);
    void applyPresetState (const void* data, int sizeInBytes);

    /** Буфер для осциллографа: возвращает указатель на последние сэмплы (моно) и их число. Читать только из message thread. */
    void getScopeReadBuffer (const float** outData, int* outCount) const;

    /** MIDI Learn: включить/выключить режим привязки CC к параметрам (для работы без DAW). */
    void setMidiLearnMode (bool on);
    /** MIDI Learn: установить параметр, к которому привязывается следующий полученный CC (вызывается из UI при клике по контролу). */
    void setMidiLearnTarget (const juce::String& paramId);
    /** Режим MIDI Learn включён? */
    bool getMidiLearnMode() const { return midiLearnMode.load(); }

    /** Немедленно отпустить ноту (для A-440 и др.). */
    void stopNote (int noteNumber);

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

private:
    //==============================================================================
    // Parameter management
    juce::AudioProcessorValueTreeState parameters;
    juce::MidiKeyboardState midiKeyboardState;  // For virtual keyboard

    // Parameter IDs
    static constexpr const char* waveformParamId = "waveform";
    static constexpr const char* waveform2ParamId = "waveform2";
    static constexpr const char* osc2MixParamId = "osc2Mix";
    static constexpr const char* osc2DetuneParamId = "osc2Detune";
    static constexpr const char* osc1FrequencyParamId = "osc1Frequency";
    static constexpr const char* osc1SyncParamId = "osc1Sync";
    static constexpr const char* osc1FootageParamId = "osc1Footage";
    static constexpr const char* osc2FootageParamId = "osc2Footage";
    static constexpr const char* waveform3ParamId = "waveform3";
    static constexpr const char* osc3MixParamId = "osc3Mix";
    static constexpr const char* osc3DetuneParamId = "osc3Detune";
    static constexpr const char* osc3FootageParamId = "osc3Footage";
    static constexpr const char* tuneParamId = "tune";
    static constexpr const char* glideTimeParamId = "glideTime";
    static constexpr const char* modMixParamId = "modMix";
    static constexpr const char* oscModToggleParamId = "oscModToggle";
    static constexpr const char* filterModToggleParamId = "filterModToggle";
    static constexpr const char* modWheelParamId = "modWheel";
    static constexpr const char* subOscMixParamId = "subOscMix";
    static constexpr const char* amplitudeParamId = "amplitude";
    static constexpr const char* attackParamId = "attack";
    static constexpr const char* decayParamId = "decay";
    static constexpr const char* sustainParamId = "sustain";
    static constexpr const char* loudnessAttackParamId = "loudnessAttack";
    static constexpr const char* loudnessDecayParamId = "loudnessDecay";
    static constexpr const char* loudnessSustainParamId = "loudnessSustain";
    static constexpr const char* filterCutoffParamId = "filterCutoff";
    static constexpr const char* filterResonanceParamId = "filterResonance";
    static constexpr const char* adsrToFilterParamId = "adsrToFilter";
    static constexpr const char* pitchBendParamId = "pitchBend";
    static constexpr const char* pitchBendRangeParamId = "pitchBendRange";
    static constexpr const char* masterVolumeParamId = "masterVolume";
    static constexpr const char* unisonParamId = "unison";
    static constexpr const char* voiceDetuneParamId = "voiceDetune";
    static constexpr const char* polyphonicParamId = "polyphonic";
    static constexpr const char* arpEnabledParamId = "arpEnabled";
    static constexpr const char* arpModeParamId = "arpMode";
    static constexpr const char* arpTempoParamId = "arpTempo";
    static constexpr const char* arpGateParamId = "arpGate";
    static constexpr const char* arpOctavesParamId = "arpOctaves";
    static constexpr const char* arpHostSyncParamId = "arpHostSync";
    static constexpr const char* arpSwingParamId = "arpSwing";
    static constexpr const char* arpRateParamId = "arpRate";

    // Parameter creation
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    //==============================================================================
    // DSP components (thread-safe, no allocations in audio thread)
    VoiceManager voiceManager;  // Polyphonic voice manager
    LowPassFilter filter;
    LFO lfo;
    Arpeggiator arpeggiator;

    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;

    // Velocity-to-filter: последняя velocity при noteOn (для модуляции cutoff)
    float lastNoteOnVelocity = 0.5f;

    // Уровень выхода для индикатора (атомарный, пишется в audio thread)
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<float> outputLevelL { 0.0f };
    std::atomic<float> outputLevelR { 0.0f };
    std::atomic<float> peakHoldL { 0.0f };
    std::atomic<float> peakHoldR { 0.0f };
    std::atomic<int> overloadCount { 0 };

    // Осциллограф: двойной буфер (audio thread пишет в один, UI читает другой)
    static constexpr int scopeSize = 512;
    std::array<std::array<float, scopeSize>, 2> scopeBuffers {};
    std::atomic<int> scopeWriteIndex { 0 };
    int scopeWritePos = 0;  // только в audio thread

    // Текущий пресет (0=Init … 13=Arp Pluck)
    int currentProgram = 0;
    int selectedPresetId = 1;  // 1–14 встроенные, 15+ пользовательские
    std::vector<std::pair<juce::String, juce::MemoryBlock>> userPresets;
    
    // Helper methods
    void processMidiMessages (juce::MidiBuffer& midiMessages);
    static uint32_t makeCCKey (int midiChannel, int controllerNumber);

    // MIDI Learn: привязка CC к параметрам (standalone / без DAW)
    std::map<uint32_t, juce::String> midiCCToParamMap;
    // MIDI Learn: Pitch Bend (не CC) — канал 1–16 → paramId
    std::map<int, juce::String> midiPitchBendToParamMap;
    juce::CriticalSection midiLearnLock;
    std::atomic<bool> midiLearnMode { false };
    juce::String midiLearnTargetParamId;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModularSynthAudioProcessor)
};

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

    /** Индекс текущего пресета (0=Init, 1=Bass, 2=Lead, 3=Pad). */
    int getCurrentProgramIndex() const { return currentProgram; }

    /** Буфер для осциллографа: возвращает указатель на последние сэмплы (моно) и их число. Читать только из message thread. */
    void getScopeReadBuffer (const float** outData, int* outCount) const;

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
    static constexpr const char* arpPatternParamId = "arpPattern";
    static constexpr const char* arpTempoParamId = "arpTempo";
    static constexpr const char* arpGateTimeParamId = "arpGateTime";
    static constexpr const char* arpOctaveRangeParamId = "arpOctaveRange";
    static constexpr const char* arpChordTypeParamId = "arpChordType";
    static constexpr const char* arpKeyRootParamId = "arpKeyRoot";
    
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
    
    // Arpeggiator state
    std::vector<int> heldNotes;
    std::vector<int> chordNotesBuffer;  // reused in processBlock to avoid allocations
    int currentArpNote = -1;

    // Velocity-to-filter: последняя velocity при noteOn (для модуляции cutoff)
    float lastNoteOnVelocity = 0.5f;

    // Уровень выхода для индикатора (атомарный, пишется в audio thread)
    std::atomic<float> outputLevel { 0.0f };

    // Осциллограф: двойной буфер (audio thread пишет в один, UI читает другой)
    static constexpr int scopeSize = 512;
    std::array<std::array<float, scopeSize>, 2> scopeBuffers {};
    std::atomic<int> scopeWriteIndex { 0 };
    int scopeWritePos = 0;  // только в audio thread

    // Текущий пресет (0=Init, 1=Bass, 2=Lead, 3=Pad)
    int currentProgram = 0;
    
    // Helper methods
    void processMidiMessages (juce::MidiBuffer& midiMessages);
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModularSynthAudioProcessor)
};

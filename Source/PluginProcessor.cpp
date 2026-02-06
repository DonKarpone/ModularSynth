/*
  ==============================================================================

    PluginProcessor.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

//==============================================================================
ModularSynthAudioProcessor::ModularSynthAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
     parameters (*this, nullptr, juce::Identifier ("ModularSynthParams"), createParameterLayout())
#else
     : parameters (*this, nullptr, juce::Identifier ("ModularSynthParams"), createParameterLayout())
#endif
{
}

ModularSynthAudioProcessor::~ModularSynthAudioProcessor()
{
}

//==============================================================================
const juce::String ModularSynthAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ModularSynthAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool ModularSynthAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool ModularSynthAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double ModularSynthAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int ModularSynthAudioProcessor::getNumPrograms()
{
    return 14;  // Init, Bass, Lead, Pad + 10 additional presets
}

int ModularSynthAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

void ModularSynthAudioProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, 13, index);
    if (index == currentProgram)
        return;
    currentProgram = index;

    // Вспомогательная установка параметра по нативному значению
    auto setParam = [this] (const char* id, float nativeVal)
    {
        auto* p = parameters.getParameter (id);
        if (p != nullptr)
            p->setValueNotifyingHost (p->convertTo0to1 (nativeVal));
    };

    // Сначала сбрасываем все параметры к умолчанию (Init)
    for (const auto& id : getParameterIdsForReset())
    {
        auto* p = parameters.getParameter (id);
        if (p != nullptr)
            p->setValueNotifyingHost (p->getDefaultValue());
    }

    // Переопределения для Init / Bass / Lead / Pad — стабильный тон и соответствие пресетам
    switch (index)
    {
        case 0: // Init — чистый один тембр как Minimoog (только OSC 1)
            setParam (attackParamId, 0.01f);
            setParam (decayParamId, 0.3f);
            setParam (sustainParamId, 70.0f);
            setParam (loudnessAttackParamId, 0.01f);
            setParam (loudnessDecayParamId, 0.3f);
            setParam (loudnessSustainParamId, 70.0f);
            setParam (waveformParamId, 0.0f);   // Sine
            setParam (osc1FootageParamId, 1);   // 16′ (индекс 1)
            setParam (osc2MixParamId, 0.0f);   // только OSC 1
            setParam (osc3MixParamId, 0.0f);
            setParam (subOscMixParamId, 0.0f);
            setParam (filterCutoffParamId, 64.0f);
            setParam (amplitudeParamId, 0.7f);
            break;
        case 1: // Bass — низкий, 32′, Saw + sub, тёмный фильтр
            setParam (waveformParamId, 1.0f);   // Saw
            setParam (osc1FootageParamId, 0);   // 32′ — октава ниже
            setParam (osc2FootageParamId, 0);
            setParam (subOscMixParamId, 0.5f);
            setParam (filterCutoffParamId, 28.0f);
            setParam (attackParamId, 0.01f);
            setParam (decayParamId, 0.35f);
            setParam (sustainParamId, 45.0f);
            setParam (loudnessAttackParamId, 0.01f);
            setParam (loudnessDecayParamId, 0.35f);
            setParam (loudnessSustainParamId, 45.0f);
            setParam (amplitudeParamId, 0.75f);
            break;
        case 2: // Lead — яркий, 16′, Saw + Square, открытый фильтр
            setParam (waveformParamId, 1.0f);   // Saw
            setParam (waveform2ParamId, 2.0f);  // Square
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.35f);
            setParam (osc2DetuneParamId, 7.0f);
            setParam (filterCutoffParamId, 85.0f);
            setParam (attackParamId, 0.01f);
            setParam (decayParamId, 0.25f);
            setParam (sustainParamId, 65.0f);
            setParam (loudnessAttackParamId, 0.01f);
            setParam (loudnessDecayParamId, 0.25f);
            setParam (loudnessSustainParamId, 65.0f);
            break;
        case 3: // Pad — мягкий, 16′, Sine + Tri, длинная огибающая
            setParam (waveformParamId, 0.0f);   // Sine
            setParam (waveform2ParamId, 3.0f); // Triangle
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.4f);
            setParam (osc2DetuneParamId, 5.0f);
            setParam (attackParamId, 0.6f);
            setParam (decayParamId, 0.7f);
            setParam (sustainParamId, 70.0f);
            setParam (loudnessAttackParamId, 0.6f);
            setParam (loudnessDecayParamId, 0.7f);
            setParam (loudnessSustainParamId, 70.0f);
            setParam (filterCutoffParamId, 95.0f);
            break;
        case 4: // Pluck — короткий щипок, 8′, яркий
            setParam (waveformParamId, 2.0f);   // Square
            setParam (osc1FootageParamId, 2);   // 8′
            setParam (osc2MixParamId, 0.0f);
            setParam (osc3MixParamId, 0.0f);
            setParam (subOscMixParamId, 0.0f);
            setParam (attackParamId, 0.005f);
            setParam (decayParamId, 0.15f);
            setParam (sustainParamId, 0.0f);
            setParam (loudnessAttackParamId, 0.005f);
            setParam (loudnessDecayParamId, 0.15f);
            setParam (loudnessSustainParamId, 0.0f);
            setParam (filterCutoffParamId, 90.0f);
            setParam (filterResonanceParamId, 2.0f);
            break;
        case 5: // Strings — медленный attack, Sine + Triangle, средний фильтр
            setParam (waveformParamId, 0.0f);   // Sine
            setParam (waveform2ParamId, 3.0f); // Triangle
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.5f);
            setParam (osc2DetuneParamId, 3.0f);
            setParam (attackParamId, 0.4f);
            setParam (decayParamId, 0.5f);
            setParam (sustainParamId, 75.0f);
            setParam (loudnessAttackParamId, 0.4f);
            setParam (loudnessDecayParamId, 0.5f);
            setParam (loudnessSustainParamId, 75.0f);
            setParam (filterCutoffParamId, 72.0f);
            setParam (glideTimeParamId, 80.0f);
            break;
        case 6: // Brass — пилообразный, яркий фильтр, средняя огибающая
            setParam (waveformParamId, 1.0f);   // Saw
            setParam (waveform2ParamId, 2.0f); // Square
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.3f);
            setParam (osc2DetuneParamId, -5.0f);
            setParam (attackParamId, 0.02f);
            setParam (decayParamId, 0.2f);
            setParam (sustainParamId, 70.0f);
            setParam (loudnessAttackParamId, 0.02f);
            setParam (loudnessDecayParamId, 0.2f);
            setParam (loudnessSustainParamId, 70.0f);
            setParam (filterCutoffParamId, 100.0f);
            setParam (filterResonanceParamId, 1.5f);
            break;
        case 7: // Organ — синус, длинный sustain, минимум attack
            setParam (waveformParamId, 0.0f);   // Sine
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.0f);
            setParam (osc3MixParamId, 0.0f);
            setParam (subOscMixParamId, 0.0f);
            setParam (attackParamId, 0.01f);
            setParam (decayParamId, 0.1f);
            setParam (sustainParamId, 100.0f);
            setParam (loudnessAttackParamId, 0.01f);
            setParam (loudnessDecayParamId, 0.1f);
            setParam (loudnessSustainParamId, 100.0f);
            setParam (filterCutoffParamId, 127.0f);
            break;
        case 8: // Synth Bass 2 — 32′, квадрат, больше резонанса
            setParam (waveformParamId, 2.0f);   // Square
            setParam (osc1FootageParamId, 0);   // 32′
            setParam (osc2FootageParamId, 0);
            setParam (osc2MixParamId, 0.25f);
            setParam (osc2DetuneParamId, 8.0f);
            setParam (subOscMixParamId, 0.4f);
            setParam (filterCutoffParamId, 35.0f);
            setParam (filterResonanceParamId, 3.0f);
            setParam (attackParamId, 0.01f);
            setParam (decayParamId, 0.3f);
            setParam (sustainParamId, 50.0f);
            setParam (loudnessAttackParamId, 0.01f);
            setParam (loudnessDecayParamId, 0.3f);
            setParam (loudnessSustainParamId, 50.0f);
            break;
        case 9: // Dark Pad — тёмный фильтр, медленный attack, треугольник
            setParam (waveformParamId, 3.0f);   // Triangle
            setParam (waveform2ParamId, 0.0f);  // Sine
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.35f);
            setParam (osc2DetuneParamId, 4.0f);
            setParam (attackParamId, 0.8f);
            setParam (decayParamId, 0.9f);
            setParam (sustainParamId, 75.0f);
            setParam (loudnessAttackParamId, 0.8f);
            setParam (loudnessDecayParamId, 0.9f);
            setParam (loudnessSustainParamId, 75.0f);
            setParam (filterCutoffParamId, 38.0f);
            break;
        case 10: // Bell — высокий регистр 4′, быстрый decay
            setParam (waveformParamId, 0.0f);   // Sine
            setParam (waveform2ParamId, 3.0f);  // Triangle
            setParam (osc1FootageParamId, 3);   // 4′
            setParam (osc2FootageParamId, 4);   // 2′
            setParam (osc2MixParamId, 0.45f);
            setParam (osc2DetuneParamId, 12.0f);
            setParam (attackParamId, 0.002f);
            setParam (decayParamId, 0.4f);
            setParam (sustainParamId, 20.0f);
            setParam (loudnessAttackParamId, 0.002f);
            setParam (loudnessDecayParamId, 0.4f);
            setParam (loudnessSustainParamId, 20.0f);
            setParam (filterCutoffParamId, 110.0f);
            break;
        case 11: // PWM Lead — квадрат + пила, детун, открытый фильтр
            setParam (waveformParamId, 1.0f);   // Saw
            setParam (waveform2ParamId, 2.0f); // Square
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.5f);
            setParam (osc2DetuneParamId, 9.0f);
            setParam (filterCutoffParamId, 105.0f);
            setParam (filterResonanceParamId, 1.0f);
            setParam (attackParamId, 0.015f);
            setParam (decayParamId, 0.2f);
            setParam (sustainParamId, 68.0f);
            setParam (loudnessAttackParamId, 0.015f);
            setParam (loudnessDecayParamId, 0.2f);
            setParam (loudnessSustainParamId, 68.0f);
            setParam (unisonParamId, 1.0f);
            setParam (voiceDetuneParamId, 8.0f);
            break;
        case 12: // Sub Boom — 32′, тяжёлый sub, очень тёмный
            setParam (waveformParamId, 1.0f);   // Saw
            setParam (osc1FootageParamId, 0);   // 32′
            setParam (osc2MixParamId, 0.0f);
            setParam (osc3MixParamId, 0.0f);
            setParam (subOscMixParamId, 0.85f);
            setParam (filterCutoffParamId, 22.0f);
            setParam (filterResonanceParamId, 4.0f);
            setParam (attackParamId, 0.02f);
            setParam (decayParamId, 0.4f);
            setParam (sustainParamId, 40.0f);
            setParam (loudnessAttackParamId, 0.02f);
            setParam (loudnessDecayParamId, 0.4f);
            setParam (loudnessSustainParamId, 40.0f);
            setParam (polyphonicParamId, 0.0f);  // mono sub
            break;
        case 13: // Arp Pluck — плаки, 16′, треугольник, короткий decay
            setParam (waveformParamId, 3.0f);   // Triangle
            setParam (osc1FootageParamId, 1);   // 16′
            setParam (osc2MixParamId, 0.2f);
            setParam (osc2DetuneParamId, 6.0f);
            setParam (osc2FootageParamId, 2);   // 8′
            setParam (attackParamId, 0.003f);
            setParam (decayParamId, 0.12f);
            setParam (sustainParamId, 10.0f);
            setParam (loudnessAttackParamId, 0.003f);
            setParam (loudnessDecayParamId, 0.12f);
            setParam (loudnessSustainParamId, 10.0f);
            setParam (filterCutoffParamId, 78.0f);
            setParam (filterResonanceParamId, 2.5f);
            setParam (glideTimeParamId, 25.0f);
            break;
        default:
            break;
    }
}

const juce::String ModularSynthAudioProcessor::getProgramName (int index)
{
    switch (juce::jlimit (0, 13, index))
    {
        case 0:  return "Init";
        case 1:  return "Bass";
        case 2:  return "Lead";
        case 3:  return "Pad";
        case 4:  return "Pluck";
        case 5:  return "Strings";
        case 6:  return "Brass";
        case 7:  return "Organ";
        case 8:  return "Synth Bass 2";
        case 9:  return "Dark Pad";
        case 10: return "Bell";
        case 11: return "PWM Lead";
        case 12: return "Sub Boom";
        case 13: return "Arp Pluck";
        default: return "Init";
    }
}

void ModularSynthAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

int ModularSynthAudioProcessor::getNumUserPresets() const
{
    return static_cast<int> (userPresets.size());
}

juce::String ModularSynthAudioProcessor::getUserPresetName (int index) const
{
    if (index >= 0 && index < static_cast<int> (userPresets.size()))
        return userPresets[static_cast<size_t> (index)].first;
    return {};
}

void ModularSynthAudioProcessor::addUserPreset (const juce::String& name, const juce::MemoryBlock& state)
{
    userPresets.push_back ({ name, state });
}

void ModularSynthAudioProcessor::replaceUserPreset (int index, const juce::MemoryBlock& state)
{
    if (index >= 0 && index < static_cast<int> (userPresets.size()))
        userPresets[static_cast<size_t> (index)].second = state;
}

void ModularSynthAudioProcessor::loadUserPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (userPresets.size()))
        return;
    const auto& block = userPresets[static_cast<size_t> (index)].second;
    applyPresetState (block.getData(), static_cast<int> (block.getSize()));
}

void ModularSynthAudioProcessor::getPresetState (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> paramsXml (state.createXml());
    juce::XmlElement root ("ModularSynthPreset");
    root.addChildElement (paramsXml.release());
    juce::XmlElement midiNode ("MidiLearn");
    {
        juce::ScopedLock sl (const_cast<juce::CriticalSection&> (midiLearnLock));
        for (const auto& pair : midiCCToParamMap)
        {
            auto* e = new juce::XmlElement ("map");
            e->setAttribute ("ch", static_cast<int> (pair.first >> 8));
            e->setAttribute ("cc", static_cast<int> (pair.first & 0xFF));
            e->setAttribute ("param", pair.second);
            midiNode.addChildElement (e);
        }
        for (const auto& pair : midiPitchBendToParamMap)
        {
            auto* e = new juce::XmlElement ("pb");
            e->setAttribute ("ch", pair.first);
            e->setAttribute ("param", pair.second);
            midiNode.addChildElement (e);
        }
    }
    root.addChildElement (new juce::XmlElement (midiNode));
    copyXmlToBinary (root, dest);
}

void ModularSynthAudioProcessor::applyPresetState (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml.get() == nullptr || xml->getTagName() != "ModularSynthPreset")
        return;
    auto* paramsChild = xml->getChildElement (0);
    if (paramsChild != nullptr)
        parameters.replaceState (juce::ValueTree::fromXml (*paramsChild));
    auto* midiNode = xml->getChildByName ("MidiLearn");
    if (midiNode != nullptr)
    {
        juce::ScopedLock sl (midiLearnLock);
        midiCCToParamMap.clear();
        midiPitchBendToParamMap.clear();
        for (auto* e : midiNode->getChildIterator())
        {
            if (e->getTagName() == "pb" && e->hasAttribute ("ch") && e->hasAttribute ("param"))
                midiPitchBendToParamMap[e->getIntAttribute ("ch")] = e->getStringAttribute ("param");
            else if (e->hasAttribute ("ch") && e->hasAttribute ("cc") && e->hasAttribute ("param"))
            {
                const uint32_t key = makeCCKey (e->getIntAttribute ("ch"), e->getIntAttribute ("cc"));
                midiCCToParamMap[key] = e->getStringAttribute ("param");
            }
        }
    }
}

void ModularSynthAudioProcessor::getScopeReadBuffer (const float** outData, int* outCount) const
{
    int readIdx = 1 - scopeWriteIndex.load (std::memory_order_acquire);
    *outData = scopeBuffers[static_cast<size_t>(readIdx)].data();
    *outCount = scopeSize;
}

void ModularSynthAudioProcessor::getMeterLevels (float* outL, float* outR, float* outPeakL, float* outPeakR, int* outOverload) const
{
    if (outL) *outL = outputLevelL.load();
    if (outR) *outR = outputLevelR.load();
    if (outPeakL) *outPeakL = peakHoldL.load();
    if (outPeakR) *outPeakR = peakHoldR.load();
    if (outOverload) *outOverload = overloadCount.load();
}

juce::StringArray ModularSynthAudioProcessor::getParameterIdsForReset() const
{
    return juce::StringArray (
        waveformParamId, waveform2ParamId, osc2MixParamId, osc2DetuneParamId,
        osc1FrequencyParamId, osc1SyncParamId, osc1FootageParamId, osc2FootageParamId,
        waveform3ParamId, osc3MixParamId, osc3DetuneParamId, osc3FootageParamId,
        tuneParamId, glideTimeParamId, modMixParamId, oscModToggleParamId, filterModToggleParamId, modWheelParamId,
        subOscMixParamId, amplitudeParamId,
        attackParamId, decayParamId, sustainParamId,
        loudnessAttackParamId, loudnessDecayParamId, loudnessSustainParamId,
        filterCutoffParamId, filterResonanceParamId, adsrToFilterParamId,
        pitchBendParamId, pitchBendRangeParamId, masterVolumeParamId,
        unisonParamId, voiceDetuneParamId, polyphonicParamId,
        arpEnabledParamId, arpModeParamId, arpTempoParamId, arpGateParamId, arpOctavesParamId, arpHostSyncParamId, arpSwingParamId, arpRateParamId
    );
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout ModularSynthAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    
    // Oscillator 1 waveform parameter (Minimoog: 5 waves — Sine, Saw, Square, Tri, Mixed)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        waveformParamId,
        "Waveform",
        juce::StringArray ("Sine", "Sawtooth", "Square", "Triangle", "Mixed"),
        0  // Default: Sine
    ));
    
    // Oscillator 2 waveform parameter
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        waveform2ParamId,
        "Waveform 2",
        juce::StringArray ("Sine", "Sawtooth", "Square", "Triangle", "Mixed"),
        0  // Default: Sine
    ));
    
    // Oscillator 2 mix parameter
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        osc2MixParamId,
        "Osc 2 Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f  // Default: 0 (only osc1)
    ));
    
    // Oscillator 2 detune parameter
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        osc2DetuneParamId,
        "Osc 2 Detune",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
        0.0f  // Default: 0 (no detune)
    ));
    
    // Oscillator 1 frequency (detune in semitones; no UI knob — replaced by SYNC toggle)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        osc1FrequencyParamId,
        "Osc 1 Frequency",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
        0.0f  // Default: 0
    ));
    // Oscillator 1 SYNC: phase reset on note-on (toggle in Oscillator Bank)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        osc1SyncParamId,
        "Osc 1 Sync",
        false  // Default: off
    ));
    // Oscillator footage (Minimoog-style 32′–2′): 0=32′, 1=16′, 2=8′, 3=4′, 4=2′
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        osc1FootageParamId,
        "Osc 1 Footage",
        juce::StringArray ("32′", "16′", "8′", "4′", "2′"),
        1  // Default: 16′ (fundamental)
    ));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        osc2FootageParamId,
        "Osc 2 Footage",
        juce::StringArray ("32′", "16′", "8′", "4′", "2′"),
        1  // Default: 16′
    ));
    
    // Oscillator 3 (Minimoog-style third VCO)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        waveform3ParamId,
        "Waveform 3",
        juce::StringArray ("Sine", "Sawtooth", "Square", "Triangle", "Mixed"),
        0  // Default: Sine
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        osc3MixParamId,
        "Osc 3 Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f  // Default: 0 (off)
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        osc3DetuneParamId,
        "Osc 3 Detune",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
        0.0f  // Default: 0
    ));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        osc3FootageParamId,
        "Osc 3 Footage",
        juce::StringArray ("32′", "16′", "8′", "4′", "2′"),
        1  // Default: 16′
    ));
    
    // CONTROLLERS (Minimoog): TUNE — высота тона первого осциллятора (±12 полутонов)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        tuneParamId,
        "Tune",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
        0.0f  // По умолчанию: 0
    ));
    
    // Портаменто (время перехода между нотами, мс) — линейный skew, чтобы не было скачка при движении от 0
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        glideTimeParamId,
        "Glide",
        juce::NormalisableRange<float> (0.0f, 2000.0f, 0.5f, 1.0f),
        0.0f  // По умолчанию: выкл
    ));
    
    // MOD MIX — сила воздействия колеса MOD (действует только при Osc Mod или Filter Mod)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        modMixParamId,
        "Mod Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.5f  // По умолчанию: 0.5
    ));
    
    // Oscillator Modulation: тумблер — маршрут Mod Wheel на высоту осцилляторов
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        oscModToggleParamId,
        "Oscillator Modulation",
        false  // По умолчанию: выкл
    ));
    
    // Filter Modulation: тумблер — маршрут Mod Wheel на частоту среза фильтра
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        filterModToggleParamId,
        "Filter Modulation",
        false  // По умолчанию: выкл
    ));
    
    // Mod Wheel (0..1) — отдельный параметр; эффект только при включённом Osc Mod или Filter Mod и через MOD MIX
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        modWheelParamId,
        "Mod Wheel",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f  // По умолчанию: 0
    ));
    
    // Суб-осциллятор (октава ниже, синус, 0..1)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        subOscMixParamId,
        "Sub Osc",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f  // По умолчанию: выкл
    ));
    
    // Amplitude parameter
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        amplitudeParamId,
        "Amplitude",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.85f  // Default: нормализованный уровень
    ));
    
    // ADSR parameters (Nord Stage 3 style: 0-10 seconds) — дефолты под чистый устойчивый тон
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        attackParamId,
        "Attack",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f, 0.3f),  // 0-10 seconds, logarithmic
        0.01f  // Default: 10 ms — плавное появление без удара
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        decayParamId,
        "Decay",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f, 0.3f),  // 0-10 seconds, logarithmic
        0.3f  // Default: 0.3 seconds
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        sustainParamId,
        "Sustain",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),  // 0-100%
        70.0f  // Default: 70% — чёткий устойчивый тон
    ));
    
    // Loudness Counter (VCA envelope): Attack — объём постепенно увеличивается; Decay — объём затухает при удержании; Sustain — уровень до отпускания
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        loudnessAttackParamId,
        "Loudness Attack",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f, 0.3f),
        0.01f  // Default: 10 ms
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        loudnessDecayParamId,
        "Loudness Decay",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f, 0.3f),
        0.3f  // Default: 0.3 s
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        loudnessSustainParamId,
        "Loudness Sustain",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        70.0f  // Default: 70%
    ));
    
    // Filter parameters (cutoff, emphasis/resonance)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        filterCutoffParamId,
        "Filter Cutoff",
        juce::NormalisableRange<float> (0.0f, 127.0f, 0.1f),  // Nord style: 0-127
        64.0f  // Default: 64 (middle position)
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        filterResonanceParamId,
        "Emphasis",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f),  // 0-10 (resonance / Q)
        0.5f  // Default: low emphasis
    ));
    
    // ADSR to Filter modulation
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        adsrToFilterParamId,
        "ADSR to Filter",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f  // Default: 0 (no modulation)
    ));
    
    // Pitch Bend (Minimoog-style wheel): -1 = down, 0 = center, +1 = up (range задаётся pitchBendRange)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        pitchBendParamId,
        "Pitch Bend",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f),
        0.0f  // Default: center
    ));
    // Pitch Bend Range: сила изменения высоты колеса BEND (2–24 полутонов)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        pitchBendRangeParamId,
        "Pitch Bend Range",
        juce::NormalisableRange<float> (2.0f, 24.0f, 0.5f),
        2.0f  // Default: ±2 semitones
    ));
    
    // Master volume (Output section): 0–100%, без перегрузки при полифонии
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        masterVolumeParamId,
        "Master Volume",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f),
        70.0f  // Default: 70%
    ));
    // Output section: Unison (stack voices per note)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        unisonParamId,
        "Unison",
        false  // Default: off
    ));
    // Voice detune (unison detune amount, cents)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        voiceDetuneParamId,
        "Voice Detune",
        juce::NormalisableRange<float> (0.0f, 50.0f, 0.1f),
        5.0f  // Default: 5 cents
    ));
    // Polyphonic mode (when false = mono, one note at a time)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        polyphonicParamId,
        "Polyphonic",
        true  // Default: polyphonic
    ));

    // Arpeggiator
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        arpEnabledParamId,
        "Arpeggiator On",
        false  // Default: off
    ));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        arpModeParamId,
        "Arpeggiator Mode",
        juce::StringArray ("Up", "Down", "UpDown", "Random", "Custom"),
        0  // Default: Up
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        arpTempoParamId,
        "Arpeggiator Tempo",
        juce::NormalisableRange<float> (60.0f, 300.0f, 1.0f),
        120.0f  // Default: 120 BPM
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        arpGateParamId,
        "Arpeggiator Gate",
        juce::NormalisableRange<float> (0.1f, 1.0f, 0.01f),
        0.8f  // Default: 80%
    ));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        arpOctavesParamId,
        "Arpeggiator Octaves",
        1, 4,
        1  // Default: 1 octave
    ));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        arpHostSyncParamId,
        "Arpeggiator Host Sync",
        false  // Default: use manual tempo
    ));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        arpSwingParamId,
        "Arpeggiator Swing",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f  // Default: no swing (straight)
    ));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        arpRateParamId,
        "Arpeggiator Rate",
        juce::StringArray ("1/4", "1/8", "1/16"),
        2  // Default: 1/16
    ));
    
    return { params.begin(), params.end() };
}

//==============================================================================
void ModularSynthAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Store sample rate and block size for DSP calculations
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    
    // Initialize DSP components
    voiceManager.prepare (sampleRate);
    arpeggiator.prepare (sampleRate);
    filter.prepare (sampleRate);
    filter.setCutoffFrequency (10000.0f);
    filter.setResonance (1.0f);
    lfo.prepare (sampleRate);
    lfo.setFrequency (1.0f);
    lfo.setDepth (1.0f);
}

void ModularSynthAudioProcessor::releaseResources()
{
    // TODO: Clean up DSP resources if needed
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool ModularSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // Support mono and stereo; BusesProperties defaults to stereo
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

uint32_t ModularSynthAudioProcessor::makeCCKey (int midiChannel, int controllerNumber)
{
    return (static_cast<uint32_t> (juce::jlimit (0, 15, midiChannel)) << 8)
         | static_cast<uint32_t> (juce::jlimit (0, 127, controllerNumber));
}

void ModularSynthAudioProcessor::setMidiLearnMode (bool on)
{
    midiLearnMode.store (on);
    if (! on)
    {
        juce::ScopedLock sl (midiLearnLock);
        midiLearnTargetParamId.clear();
    }
}

void ModularSynthAudioProcessor::setMidiLearnTarget (const juce::String& paramId)
{
    juce::ScopedLock sl (midiLearnLock);
    midiLearnTargetParamId = paramId;
}

void ModularSynthAudioProcessor::stopNote (int noteNumber)
{
    voiceManager.noteOff (noteNumber);
}

void ModularSynthAudioProcessor::processMidiMessages (juce::MidiBuffer& midiMessages)
{
    // Один проход в порядке времени (MidiBuffer в JUCE уже отсортирован по sample position).
    for (const auto metadata : midiMessages)
    {
        auto message = metadata.getMessage();
        if (message.isNoteOn() && message.getFloatVelocity() > 0.0f)
        {
            int noteNumber = message.getNoteNumber();
            float velocity = message.getFloatVelocity();
            float velocityScaled = velocity * 0.78f;
            lastNoteOnVelocity = velocityScaled;
            voiceManager.noteOn (noteNumber, velocityScaled);
        }
        else if (message.isNoteOn() && message.getFloatVelocity() == 0.0f)
        {
            int noteNumber = message.getNoteNumber();
            voiceManager.noteOff (noteNumber);
        }
        else if (message.isNoteOff())
        {
            int noteNumber = message.getNoteNumber();
            voiceManager.noteOff (noteNumber);
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            voiceManager.allNotesOff();
        }
        else if (message.isController())
        {
            const int channel = message.getChannel();
            const int cc = message.getControllerNumber();
            const int value = message.getControllerValue();
            const uint32_t key = makeCCKey (channel, cc);

            juce::String targetParamId;
            {
                juce::ScopedLock sl (midiLearnLock);
                targetParamId = midiLearnTargetParamId;
            }

            if (midiLearnMode.load() && targetParamId.isNotEmpty())
            {
                juce::ScopedLock sl (midiLearnLock);
                midiCCToParamMap[key] = targetParamId;
                midiLearnTargetParamId.clear();
            }
            else
            {
                juce::String paramId;
                {
                    juce::ScopedLock sl (midiLearnLock);
                    auto it = midiCCToParamMap.find (key);
                    if (it != midiCCToParamMap.end())
                        paramId = it->second;
                }
                // По умолчанию CC 1 (Mod Wheel) → modWheel, чтобы работал без MIDI Learn
                if (paramId.isEmpty() && cc == 1)
                    paramId = modWheelParamId;
                if (paramId.isNotEmpty())
                {
                    auto* param = parameters.getParameter (paramId);
                    if (param != nullptr)
                    {
                        const float normalized = static_cast<float> (value) / 127.0f;
                        param->setValueNotifyingHost (normalized);
                    }
                }
            }
        }
        else if (message.isPitchWheel())
        {
            const int channel = message.getChannel();
            const int value = message.getPitchWheelValue();  // 0–16383, центр 8192
            juce::String targetParamId;
            {
                juce::ScopedLock sl (midiLearnLock);
                targetParamId = midiLearnTargetParamId;
            }
            if (midiLearnMode.load() && targetParamId.isNotEmpty())
            {
                juce::ScopedLock sl (midiLearnLock);
                midiPitchBendToParamMap[channel] = targetParamId;
                midiLearnTargetParamId.clear();
            }
            else
            {
                juce::String paramId;
                {
                    juce::ScopedLock sl (midiLearnLock);
                    auto it = midiPitchBendToParamMap.find (channel);
                    if (it != midiPitchBendToParamMap.end())
                        paramId = it->second;
                }
                if (paramId.isNotEmpty())
                {
                    auto* param = parameters.getParameter (paramId);
                    if (param != nullptr)
                    {
                        const float bend = (value / 16383.0f - 0.5f) * 2.0f;  // -1..1
                        param->setValueNotifyingHost (param->convertTo0to1 (bend));
                    }
                }
            }
        }
    }
}

void ModularSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear any output channels that don't contain input data
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    #if JucePlugin_IsSynth
    // Clear buffer for synth
    buffer.clear();
    
    // Process MIDI from virtual keyboard
    juce::MidiBuffer virtualKeyboardMidi;
    midiKeyboardState.processNextMidiBuffer (virtualKeyboardMidi, 0, buffer.getNumSamples(), true);
    
    // Merge virtual keyboard MIDI with incoming MIDI (явный диапазон — в JUCE -1 может не копировать события)
    midiMessages.addEvents (virtualKeyboardMidi, 0, buffer.getNumSamples(), 0);

    // Arpeggiator: update params and process if enabled
    auto* arpEnabledParam = parameters.getRawParameterValue (arpEnabledParamId);
    auto* arpModeParam = parameters.getRawParameterValue (arpModeParamId);
    auto* arpTempoParam = parameters.getRawParameterValue (arpTempoParamId);
    auto* arpGateParam = parameters.getRawParameterValue (arpGateParamId);
    auto* arpOctavesParam = parameters.getRawParameterValue (arpOctavesParamId);
    auto* arpHostSyncParam = parameters.getRawParameterValue (arpHostSyncParamId);
    auto* arpSwingParam = parameters.getRawParameterValue (arpSwingParamId);
    auto* arpRateParam = parameters.getRawParameterValue (arpRateParamId);

    const bool arpEnabled = (arpEnabledParam != nullptr && *arpEnabledParam > 0.5f);
    if (arpEnabled)
    {
        arpeggiator.setMode (static_cast<Arpeggiator::Mode> (1 + juce::jlimit (0, 4, static_cast<int> (std::round ((arpModeParam != nullptr ? arpModeParam->load() : 0.0f) * 4.0f)))));
    }
    else
    {
        arpeggiator.setMode (Arpeggiator::Mode::Off);
        arpeggiator.allNotesOff();
    }
    if (arpTempoParam != nullptr) arpeggiator.setTempo (static_cast<float> (*arpTempoParam));
    if (arpGateParam != nullptr) arpeggiator.setGate (static_cast<float> (*arpGateParam));
    if (arpOctavesParam != nullptr) arpeggiator.setOctaveRange (static_cast<int> (*arpOctavesParam));
    if (arpSwingParam != nullptr) arpeggiator.setSwing (static_cast<float> (*arpSwingParam));
    if (arpRateParam != nullptr)
        arpeggiator.setStepRate (juce::jlimit (0, 2, static_cast<int> (std::round ((*arpRateParam) * 2.0f))));
    const bool hostSync = (arpHostSyncParam != nullptr && *arpHostSyncParam > 0.5f);
    arpeggiator.setHostSync (hostSync);
    if (hostSync && getPlayHead() != nullptr)
    {
        if (auto pos = getPlayHead()->getPosition())
        {
            if (pos->getBpm().hasValue())
                arpeggiator.setHostTempo (static_cast<float> (*pos->getBpm()));
        }
    }

    if (arpEnabled)
    {
        juce::MidiBuffer processedMidi;
        for (const auto metadata : midiMessages)
        {
            auto msg = metadata.getMessage();
            const int samplePos = metadata.samplePosition;
            if (msg.isNoteOn() && msg.getFloatVelocity() > 0.0f)
            {
                arpeggiator.noteOn (msg.getNoteNumber(), msg.getFloatVelocity() * 0.78f);
            }
            else if (msg.isNoteOn() && msg.getFloatVelocity() == 0.0f)
            {
                arpeggiator.noteOff (msg.getNoteNumber());
            }
            else if (msg.isNoteOff())
            {
                arpeggiator.noteOff (msg.getNoteNumber());
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                arpeggiator.allNotesOff();
                processedMidi.addEvent (msg, samplePos);
            }
            else
            {
                processedMidi.addEvent (msg, samplePos);
            }
        }
        arpeggiator.process (processedMidi, buffer.getNumSamples());
        midiMessages.swapWith (processedMidi);
    }

    // Process MIDI messages
    processMidiMessages (midiMessages);
    
    // Update oscillator parameters for all voices
    auto* waveformParam = parameters.getRawParameterValue (waveformParamId);
    auto* waveform2Param = parameters.getRawParameterValue (waveform2ParamId);
    auto* osc2MixParam = parameters.getRawParameterValue (osc2MixParamId);
    auto* osc2DetuneParam = parameters.getRawParameterValue (osc2DetuneParamId);
    auto* amplitudeParam = parameters.getRawParameterValue (amplitudeParamId);
    
    for (auto& voice : voiceManager.getVoices())
    {
        // Update oscillator 1 waveform
        if (waveformParam != nullptr)
        {
            // AudioParameterChoice returns float index, round to nearest int
            int waveformIndex = static_cast<int> (std::round (*waveformParam));
            waveformIndex = juce::jlimit (0, 4, waveformIndex);  // 5 waves: Sine, Saw, Square, Tri, Mixed
            voice.getOscillator().setWaveform (static_cast<Oscillator::Waveform> (waveformIndex));
        }
        
        // Update oscillator 2 waveform
        if (waveform2Param != nullptr)
        {
            // AudioParameterChoice returns float index, round to nearest int
            int waveform2Index = static_cast<int> (std::round (*waveform2Param));
            waveform2Index = juce::jlimit (0, 4, waveform2Index);  // 5 waves
            voice.getOscillator2().setWaveform (static_cast<Oscillator::Waveform> (waveform2Index));
        }
        
        // Update oscillator 2 mix
        if (osc2MixParam != nullptr)
            voice.setOsc2Mix (static_cast<float> (*osc2MixParam));
        
        // Update oscillator 2 detune
        if (osc2DetuneParam != nullptr)
        {
            float detune = static_cast<float> (*osc2DetuneParam);
            voice.setOsc2Detune (detune);
        }
        // Oscillator 3 (Minimoog-style)
        auto* waveform3Param = parameters.getRawParameterValue (waveform3ParamId);
        auto* osc3MixParam = parameters.getRawParameterValue (osc3MixParamId);
        auto* osc3DetuneParam = parameters.getRawParameterValue (osc3DetuneParamId);
        if (waveform3Param != nullptr)
        {
            int w3 = static_cast<int> (std::round (*waveform3Param));
            w3 = juce::jlimit (0, 4, w3);  // 5 waves
            voice.getOscillator3().setWaveform (static_cast<Oscillator::Waveform> (w3));
        }
        if (osc3MixParam != nullptr)
            voice.setOsc3Mix (static_cast<float> (*osc3MixParam));
        if (osc3DetuneParam != nullptr)
            voice.setOsc3Detune (static_cast<float> (*osc3DetuneParam));
        // Velocity sensitivity: removed from Modifier — use default 0 (ignore velocity for level)
        voice.setVelocityAmount (0.0f);
        // Footage (Minimoog 32′–2′): 0=32′, 1=16′, 2=8′, 3=4′, 4=2′
        if (auto* p1 = dynamic_cast<juce::AudioParameterChoice*> (parameters.getParameter (osc1FootageParamId)))
            voice.setOsc1Footage (p1->getIndex());
        if (auto* p2 = dynamic_cast<juce::AudioParameterChoice*> (parameters.getParameter (osc2FootageParamId)))
            voice.setOsc2Footage (p2->getIndex());
        if (auto* p3 = dynamic_cast<juce::AudioParameterChoice*> (parameters.getParameter (osc3FootageParamId)))
            voice.setOsc3Footage (p3->getIndex());
        // Портаменто и суб-осциллятор
        auto* glideParam = parameters.getRawParameterValue (glideTimeParamId);
        auto* subOscParam = parameters.getRawParameterValue (subOscMixParamId);
        if (glideParam != nullptr)
            voice.setGlideTimeMs (static_cast<float> (*glideParam));
        if (subOscParam != nullptr)
            voice.setSubOscMix (static_cast<float> (*subOscParam));
    }
    
    // Loudness Counter (VCA envelope): Attack — объём постепенно увеличивается; Decay — затухает при удержании; Sustain — уровень до отпускания
    auto* loudnessAttackParam = parameters.getRawParameterValue (loudnessAttackParamId);
    auto* loudnessDecayParam = parameters.getRawParameterValue (loudnessDecayParamId);
    auto* loudnessSustainParam = parameters.getRawParameterValue (loudnessSustainParamId);
    const float defaultRelease = 0.3f;
    if (loudnessAttackParam != nullptr && loudnessDecayParam != nullptr && loudnessSustainParam != nullptr)
    {
        float loudnessSustainNorm = (*loudnessSustainParam) / 100.0f;
        voiceManager.setEnvelopeParameters (*loudnessAttackParam, *loudnessDecayParam, loudnessSustainNorm, defaultRelease);
    }
    // Filter envelope (для модуляции фильтра CONTOUR): Attack, Decay, Sustain из блока FILTER
    auto* attackParam = parameters.getRawParameterValue (attackParamId);
    auto* decayParam = parameters.getRawParameterValue (decayParamId);
    auto* sustainParam = parameters.getRawParameterValue (sustainParamId);
    if (attackParam != nullptr && decayParam != nullptr && sustainParam != nullptr)
    {
        float sustainNorm = (*sustainParam) / 100.0f;
        voiceManager.setFilterEnvelopeParameters (*attackParam, *decayParam, sustainNorm, defaultRelease);
    }
    
    // Pitch Bend (Minimoog-style wheel): -1..1, range 2–24 semitones
    auto* pitchBendParam = parameters.getRawParameterValue (pitchBendParamId);
    if (pitchBendParam != nullptr)
        voiceManager.setPitchBend (static_cast<float> (*pitchBendParam));
    auto* pitchBendRangeParam = parameters.getRawParameterValue (pitchBendRangeParamId);
    if (pitchBendRangeParam != nullptr)
        voiceManager.setPitchBendRange (static_cast<float> (*pitchBendRangeParam));
    
    // CONTROLLERS (Minimoog): TUNE — высота первого осциллятора
    auto* tuneParam = parameters.getRawParameterValue (tuneParamId);
    if (tuneParam != nullptr)
        voiceManager.setTune (static_cast<float> (*tuneParam));
    // Osc 1 Frequency (detune in semitones; no UI — default 0)
    auto* osc1FrequencyParam = parameters.getRawParameterValue (osc1FrequencyParamId);
    if (osc1FrequencyParam != nullptr)
        voiceManager.setOsc1Frequency (static_cast<float> (*osc1FrequencyParam));
    // Osc 1 SYNC (toggle in Oscillator Bank)
    auto* osc1SyncParam = parameters.getRawParameterValue (osc1SyncParamId);
    if (osc1SyncParam != nullptr)
        voiceManager.setOsc1Sync ((*osc1SyncParam) > 0.5f);
    
    // Output section: Unison, Voice Detune, Polyphonic
    auto* unisonParam = parameters.getRawParameterValue (unisonParamId);
    if (unisonParam != nullptr)
        voiceManager.setUnison ((*unisonParam) > 0.5f);
    auto* voiceDetuneParam = parameters.getRawParameterValue (voiceDetuneParamId);
    if (voiceDetuneParam != nullptr)
        voiceManager.setVoiceDetune (static_cast<float> (*voiceDetuneParam));
    auto* polyphonicParam = parameters.getRawParameterValue (polyphonicParamId);
    if (polyphonicParam != nullptr)
        voiceManager.setPolyphonic ((*polyphonicParam) > 0.5f);
    
    // Вибрато + Mod Wheel (Osc Mod): VIB Rate/Depth removed from Modifier — use defaults; Mod Mix only when Osc Mod on
    const float defaultPitchLfoHz = 5.0f;
    voiceManager.setPitchLfoRate (defaultPitchLfoHz);
    auto* modWheelParam = parameters.getRawParameterValue (modWheelParamId);
    auto* modMixParam = parameters.getRawParameterValue (modMixParamId);
    auto* oscModToggleParam = parameters.getRawParameterValue (oscModToggleParamId);
    float pitchLfoDepth = 0.0f;
    if (oscModToggleParam != nullptr && modWheelParam != nullptr && modMixParam != nullptr
        && (*oscModToggleParam) > 0.5f)
        pitchLfoDepth = static_cast<float> (*modWheelParam) * static_cast<float> (*modMixParam);
    voiceManager.setPitchLfoDepth (pitchLfoDepth);
    
    // LFO: MOD/Rate/Depth/LFO→F removed from Modifier — use defaults (Sine, 1 Hz, depth 0, to filter 0)
    lfo.setWaveform (LFO::Waveform::Sine);
    lfo.setFrequency (1.0f);
    lfo.setDepth (0.0f);
    
    // Filter: TYPE/Drive/Key BD removed — use LowPass; Emphasis (resonance) from param
    filter.setFilterType (LowPassFilter::FilterType::LowPass);
    auto* filterCutoffParam = parameters.getRawParameterValue (filterCutoffParamId);
    auto* filterResonanceParam = parameters.getRawParameterValue (filterResonanceParamId);
    float baseCutoff = 5000.0f;
    if (filterCutoffParam != nullptr)
    {
        float norm = static_cast<float> (*filterCutoffParam) / 127.0f;  // 0..1
        // Логарифмическая шкала: равный ход слайдера = равное воспринимаемое изменение
        // 20 Hz … 20 kHz, середина ≈ 632 Hz
        baseCutoff = 20.0f * std::pow (1000.0f, norm);
    }
    float baseCutoffTracked = baseCutoff;  // key track removed
    const float lfoToFilterAmount = 0.0f;
    auto* adsrToFilterParam = parameters.getRawParameterValue (adsrToFilterParamId);
    float adsrToFilterAmount = (adsrToFilterParam != nullptr) ? static_cast<float> (*adsrToFilterParam) : 0.0f;
    
    // Get average envelope value from all active voices
    float avgEnvelope = voiceManager.getAverageEnvelopeValue();
    
    // Apply LFO modulation to filter cutoff
    float lfoValue = lfo.getNextSampleScaled();
    float lfoModulation = lfoValue * lfoToFilterAmount * baseCutoffTracked * 0.5f;  // Max 50% modulation
    
    // Mod Wheel → Filter (Minimoog: прямое открытие фильтра при движении колеса MOD)
    float modWheelFilterMod = 0.0f;
    auto* filterModToggleParam = parameters.getRawParameterValue (filterModToggleParamId);
    if (filterModToggleParam != nullptr && modWheelParam != nullptr && modMixParam != nullptr
        && (*filterModToggleParam) > 0.5f)
    {
        float modAmount = static_cast<float> (*modWheelParam) * static_cast<float> (*modMixParam);
        modWheelFilterMod = modAmount * (20000.0f - baseCutoffTracked);
    }
    
    // Apply ADSR envelope modulation to filter cutoff
    // Envelope goes from 0.0 to 1.0, so we can modulate cutoff up or down
    // Positive modulation: envelope opens filter (increases cutoff)
    float adsrModulation = (avgEnvelope - 0.5f) * adsrToFilterAmount * baseCutoffTracked * 0.8f;  // Max 80% modulation
    
    float modulatedCutoff = baseCutoffTracked + lfoModulation + adsrModulation + modWheelFilterMod;
    modulatedCutoff = juce::jlimit (20.0f, 20000.0f, modulatedCutoff);
    filter.setCutoffFrequency (modulatedCutoff);
    float resonanceParam = (filterResonanceParam != nullptr) ? filterResonanceParam->load() : 0.5f;
    float resonance = 0.1f + resonanceParam * 0.99f;  // Map 0..10 to ~0.1..1.0 (safe Q)
    filter.setResonance (resonance);
    
    // Рендер голосов в аудио-буфер. Этот buffer — единственный выход: именно он идёт в Output (колонки).
    voiceManager.renderNextBlock (buffer, 0, buffer.getNumSamples());
    
    // Mixer amplitude (VOL 0–1)
    float baseAmplitude = (amplitudeParam != nullptr) ? static_cast<float> (*amplitudeParam) : 0.85f;
    buffer.applyGain (baseAmplitude);
    
    filter.processBlock (buffer, 0, buffer.getNumSamples());
    
    // Master volume 0–100%: при 100% — полный уровень; tanh ниже защищает от перегрузки при полифонии
    auto* masterVolumeParam = parameters.getRawParameterValue (masterVolumeParamId);
    if (masterVolumeParam != nullptr)
    {
        float volPct = masterVolumeParam->load();
        float gain = (volPct <= 0.0f) ? 0.0f : (volPct / 100.0f * 1.0f);  // max 1.0 при 100%
        buffer.applyGain (gain);
    }

    // Мягкое ограничение (tanh): защита от перегрузки при аккордах/полифонии
    const float saturationDrive = 1.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* ptr = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            ptr[i] = std::tanh (ptr[i] * saturationDrive);
    }

    // Пиковый уровень для индикатора (быстрый подъём, плавное затухание)
    float magL = buffer.getMagnitude (0, 0, buffer.getNumSamples());
    float magR = (buffer.getNumChannels() > 1) ? buffer.getMagnitude (1, 0, buffer.getNumSamples()) : magL;
    float peak = juce::jmax (magL, magR);
    float oldLevel = outputLevel.load();
    outputLevel.store (peak > oldLevel ? peak : juce::jmax (0.0f, oldLevel * 0.92f));
    outputLevelL.store (magL > outputLevelL.load() ? magL : juce::jmax (0.0f, outputLevelL.load() * 0.92f));
    outputLevelR.store (magR > outputLevelR.load() ? magR : juce::jmax (0.0f, outputLevelR.load() * 0.92f));
    float pl = peakHoldL.load(), pr = peakHoldR.load();
    peakHoldL.store (magL > pl ? magL : juce::jmax (0.0f, pl * 0.995f));
    peakHoldR.store (magR > pr ? magR : juce::jmax (0.0f, pr * 0.995f));
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* ptr = buffer.getReadPointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (ptr[i] > 1.0f || ptr[i] < -1.0f)
                overloadCount.fetch_add (1, std::memory_order_relaxed);
    }
    
    // Осциллограф: моно‑буфер (L+R)/2, двойной буфер без аллокаций в audio thread
    const int numSamples = buffer.getNumSamples();
    const int numChans = buffer.getNumChannels();
    int wIdx = scopeWriteIndex.load (std::memory_order_relaxed);
    float* wBuf = scopeBuffers[static_cast<size_t>(wIdx)].data();
    for (int i = 0; i < numSamples; ++i)
    {
        float s = (numChans > 1)
            ? 0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i))
            : buffer.getSample (0, i);
        wBuf[scopeWritePos++] = s;
        if (scopeWritePos >= scopeSize)
        {
            scopeWritePos = 0;
            scopeWriteIndex.store (1 - wIdx, std::memory_order_release);
            wIdx = 1 - wIdx;
            wBuf = scopeBuffers[static_cast<size_t>(wIdx)].data();
        }
    }
    
    // Copy to other channels if stereo (filter already handles this)
    #endif
}

//==============================================================================
bool ModularSynthAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not have an editor)
}

juce::AudioProcessorEditor* ModularSynthAudioProcessor::createEditor()
{
    return new ModularSynthAudioProcessorEditor (*this);
}

//==============================================================================
void ModularSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Вся область синтезатора: параметры, пользовательские пресеты, назначения MIDI-контроллеров
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> paramsXml (state.createXml());
    juce::XmlElement root ("ModularSynthState");
    root.addChildElement (paramsXml.release());

    auto* midiNode = new juce::XmlElement ("MidiLearn");
    {
        juce::ScopedLock sl (midiLearnLock);
        for (const auto& pair : midiCCToParamMap)
        {
            auto* e = new juce::XmlElement ("map");
            e->setAttribute ("ch", static_cast<int> (pair.first >> 8));
            e->setAttribute ("cc", static_cast<int> (pair.first & 0xFF));
            e->setAttribute ("param", pair.second);
            midiNode->addChildElement (e);
        }
        for (const auto& pair : midiPitchBendToParamMap)
        {
            auto* e = new juce::XmlElement ("pb");
            e->setAttribute ("ch", pair.first);
            e->setAttribute ("param", pair.second);
            midiNode->addChildElement (e);
        }
    }
    root.addChildElement (midiNode);

    auto* userNode = new juce::XmlElement ("UserPresets");
    userNode->setAttribute ("selectedId", selectedPresetId);
    for (const auto& p : userPresets)
    {
        auto* e = new juce::XmlElement ("preset");
        e->setAttribute ("name", p.first);
        e->setAttribute ("data", juce::Base64::toBase64 (p.second.getData(), p.second.getSize()));
        userNode->addChildElement (e);
    }
    root.addChildElement (userNode);

    copyXmlToBinary (root, destData);
}

void ModularSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState.get() == nullptr)
        return;

    if (xmlState->getTagName() == "ModularSynthState")
    {
        auto* paramsChild = xmlState->getChildElement (0);
        if (paramsChild != nullptr)
            parameters.replaceState (juce::ValueTree::fromXml (*paramsChild));

        auto* midiNode = xmlState->getChildByName ("MidiLearn");
        if (midiNode != nullptr)
        {
            juce::ScopedLock sl (midiLearnLock);
            midiCCToParamMap.clear();
            midiPitchBendToParamMap.clear();
            for (auto* e : midiNode->getChildIterator())
            {
                if (e->getTagName() == "pb" && e->hasAttribute ("ch") && e->hasAttribute ("param"))
                    midiPitchBendToParamMap[e->getIntAttribute ("ch")] = e->getStringAttribute ("param");
                else if (e->hasAttribute ("ch") && e->hasAttribute ("cc") && e->hasAttribute ("param"))
                {
                    const uint32_t key = makeCCKey (e->getIntAttribute ("ch"), e->getIntAttribute ("cc"));
                    midiCCToParamMap[key] = e->getStringAttribute ("param");
                }
            }
        }
        auto* userNode = xmlState->getChildByName ("UserPresets");
        if (userNode != nullptr)
        {
            userPresets.clear();
            selectedPresetId = userNode->getIntAttribute ("selectedId", 1);
            if (selectedPresetId >= 1 && selectedPresetId <= 14)
                currentProgram = selectedPresetId - 1;
            for (auto* e : userNode->getChildIterator())
            {
                if (e->getTagName() == "preset" && e->hasAttribute ("name") && e->hasAttribute ("data"))
                {
                    juce::MemoryBlock block;
                    juce::MemoryOutputStream mos (block, false);
                    if (juce::Base64::convertFromBase64 (mos, e->getStringAttribute ("data")))
                        userPresets.push_back ({ e->getStringAttribute ("name"), block });
                }
            }
        }
    }
    else if (xmlState->hasTagName (parameters.state.getType()))
    {
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ModularSynthAudioProcessor();
}


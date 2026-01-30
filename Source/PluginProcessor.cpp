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
    return 4;   // Init, Bass, Lead, Pad
}

int ModularSynthAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

void ModularSynthAudioProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, 3, index);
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
            setParam (filterCutoffParamId, 95.0f);
            break;
        default:
            break;
    }
}

const juce::String ModularSynthAudioProcessor::getProgramName (int index)
{
    switch (juce::jlimit (0, 3, index))
    {
        case 0: return "Init";
        case 1: return "Bass";
        case 2: return "Lead";
        case 3: return "Pad";
        default: return "Init";
    }
}

void ModularSynthAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void ModularSynthAudioProcessor::getScopeReadBuffer (const float** outData, int* outCount) const
{
    int readIdx = 1 - scopeWriteIndex.load (std::memory_order_acquire);
    *outData = scopeBuffers[static_cast<size_t>(readIdx)].data();
    *outCount = scopeSize;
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
        filterCutoffParamId, filterResonanceParamId, adsrToFilterParamId,
        pitchBendParamId, pitchBendRangeParamId, masterVolumeParamId,
        unisonParamId, voiceDetuneParamId, polyphonicParamId,
        arpEnabledParamId, arpPatternParamId, arpTempoParamId, arpGateTimeParamId,
        arpOctaveRangeParamId, arpChordTypeParamId, arpKeyRootParamId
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
        0.7f  // Default: 0.7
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
    
    // Master volume (Output section): шкала 0–10 (0 = тихо, 10 = полная громкость)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        masterVolumeParamId,
        "Master Volume",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f),
        7.0f  // Default: 7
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
    
    // Arpeggiator parameters
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        arpEnabledParamId,
        "Arpeggiator Enabled",
        false  // Default: off
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        arpPatternParamId,
        "Arpeggiator Pattern",
        juce::StringArray ("Up", "Down", "UpDown", "DownUp", "Random", "Chord"),
        0  // Default: Up
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        arpTempoParamId,
        "Arpeggiator Tempo",
        juce::NormalisableRange<float> (20.0f, 300.0f, 1.0f),
        120.0f  // Default: 120 BPM
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        arpGateTimeParamId,
        "Arpeggiator Gate Time",
        juce::NormalisableRange<float> (0.1f, 1.0f, 0.01f),
        0.5f  // Default: 50%
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        arpOctaveRangeParamId,
        "Arpeggiator Octave Range",
        1, 4,
        1  // Default: 1 octave
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        arpChordTypeParamId,
        "Arpeggiator Chord Type",
        juce::StringArray ("Major", "Minor", "Dim", "Aug", "Sus2", "Sus4", "Maj7", "Min7", "Dom7"),
        0  // Default: Major
    ));
    
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        arpKeyRootParamId,
        "Arpeggiator Key Root",
        0, 11,
        0  // Default: C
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
    filter.prepare (sampleRate);
    filter.setCutoffFrequency (10000.0f);
    filter.setResonance (1.0f);
    lfo.prepare (sampleRate);
    lfo.setFrequency (1.0f);
    lfo.setDepth (1.0f);
    arpeggiator.prepare (sampleRate);
    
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
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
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

void ModularSynthAudioProcessor::processMidiMessages (juce::MidiBuffer& midiMessages)
{
    // Update arpeggiator parameters
    auto* arpEnabledParam = parameters.getRawParameterValue (arpEnabledParamId);
    auto* arpPatternParam = parameters.getRawParameterValue (arpPatternParamId);
    auto* arpTempoParam = parameters.getRawParameterValue (arpTempoParamId);
    auto* arpGateTimeParam = parameters.getRawParameterValue (arpGateTimeParamId);
    auto* arpOctaveRangeParam = parameters.getRawParameterValue (arpOctaveRangeParamId);
    auto* arpChordTypeParam = parameters.getRawParameterValue (arpChordTypeParamId);
    auto* arpKeyRootParam = parameters.getRawParameterValue (arpKeyRootParamId);
    
    if (arpEnabledParam != nullptr)
        arpeggiator.setEnabled (*arpEnabledParam > 0.5f);
    if (arpPatternParam != nullptr)
        arpeggiator.setPattern (static_cast<Arpeggiator::Pattern> (static_cast<int> (std::round (*arpPatternParam))));
    if (arpTempoParam != nullptr)
        arpeggiator.setTempo (static_cast<double> (*arpTempoParam));
    if (arpGateTimeParam != nullptr)
        arpeggiator.setGateTime (*arpGateTimeParam);
    if (arpOctaveRangeParam != nullptr)
        arpeggiator.setOctaveRange (static_cast<int> (*arpOctaveRangeParam));
    if (arpChordTypeParam != nullptr)
        arpeggiator.setChordType (static_cast<Arpeggiator::ChordType> (static_cast<int> (std::round (*arpChordTypeParam))));
    if (arpKeyRootParam != nullptr)
        arpeggiator.setKeyRoot (static_cast<int> (*arpKeyRootParam));
    
    for (const auto metadata : midiMessages)
    {
        auto message = metadata.getMessage();
        
        // Handle Note On (including velocity=0 which is Note Off)
        if (message.isNoteOn())
        {
            int noteNumber = message.getNoteNumber();
            float velocity = message.getFloatVelocity();
            
            // Some MIDI devices send Note On with velocity=0 instead of Note Off
            if (velocity == 0.0f)
            {
                voiceManager.noteOff (noteNumber);
                // Remove from held notes
                heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), noteNumber), heldNotes.end());
            }
            else
            {
                // Add to held notes if not already present
                if (std::find (heldNotes.begin(), heldNotes.end(), noteNumber) == heldNotes.end())
                    heldNotes.push_back (noteNumber);
                
                // If arpeggiator is off, play note directly
                // Снижаем velocity, чтобы виртуальная клавиатура (и горячий MIDI) не давали перегруз
                if (! arpeggiator.getEnabled())
                {
                    float velocityScaled = velocity * 0.78f;
                    lastNoteOnVelocity = velocityScaled;
                    voiceManager.noteOn (noteNumber, velocityScaled);
                }
            }
        }
        else if (message.isNoteOff())
        {
            int noteNumber = message.getNoteNumber();
            voiceManager.noteOff (noteNumber);
            // Remove from held notes
            heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), noteNumber), heldNotes.end());
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            voiceManager.allNotesOff();
            heldNotes.clear();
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
    
    // Merge virtual keyboard MIDI with incoming MIDI
    midiMessages.addEvents (virtualKeyboardMidi, 0, -1, 0);
    
    // Process MIDI messages
    processMidiMessages (midiMessages);
    
    // Process arpeggiator if enabled (check timing for each sample in block)
    if (arpeggiator.getEnabled() && ! heldNotes.empty())
    {
        // Check multiple times per block for accurate timing
        int samplesPerBlock = buffer.getNumSamples();
        for (int i = 0; i < samplesPerBlock; ++i)
        {
            if (arpeggiator.shouldTriggerNextNote())
            {
                // Turn off previous arp note
                if (currentArpNote >= 0)
                {
                    voiceManager.noteOff (currentArpNote);
                }
                
                // Get next note from arpeggiator
                int nextNote = arpeggiator.getNextNote (heldNotes);
                
                if (nextNote >= 0)
                {
                    currentArpNote = nextNote;
                    
                    // Handle chord mode (no allocation: fill chordNotesBuffer)
                    if (arpeggiator.getPattern() == Arpeggiator::Chord)
                    {
                        arpeggiator.getChordNotes (heldNotes[0], chordNotesBuffer);
                        for (int chordNote : chordNotesBuffer)
                            voiceManager.noteOn (chordNote, 0.8f);
                    }
                    else
                    {
                        voiceManager.noteOn (nextNote, 0.8f);  // Fixed velocity for arp
                    }
                }
            }
        }
    }
    else if (! arpeggiator.getEnabled() && currentArpNote >= 0)
    {
        // Turn off arp note when arp is disabled
        voiceManager.noteOff (currentArpNote);
        currentArpNote = -1;
    }
    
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
        // Footage (Minimoog 32′–2′)
        auto* osc1FootageParam = parameters.getRawParameterValue (osc1FootageParamId);
        auto* osc2FootageParam = parameters.getRawParameterValue (osc2FootageParamId);
        if (osc1FootageParam != nullptr)
            voice.setOsc1Footage (juce::jlimit (0, 4, static_cast<int> (std::round (*osc1FootageParam * 4.0f))));
        if (osc2FootageParam != nullptr)
            voice.setOsc2Footage (juce::jlimit (0, 4, static_cast<int> (std::round (*osc2FootageParam * 4.0f))));
        auto* osc3FootageParam = parameters.getRawParameterValue (osc3FootageParamId);
        if (osc3FootageParam != nullptr)
            voice.setOsc3Footage (juce::jlimit (0, 4, static_cast<int> (std::round (*osc3FootageParam * 4.0f))));
        // Портаменто и суб-осциллятор
        auto* glideParam = parameters.getRawParameterValue (glideTimeParamId);
        auto* subOscParam = parameters.getRawParameterValue (subOscMixParamId);
        if (glideParam != nullptr)
            voice.setGlideTimeMs (static_cast<float> (*glideParam));
        if (subOscParam != nullptr)
            voice.setSubOscMix (static_cast<float> (*subOscParam));
    }
    
    // Update envelope parameters for all voices (must be done before rendering)
    auto* attackParam = parameters.getRawParameterValue (attackParamId);
    auto* decayParam = parameters.getRawParameterValue (decayParamId);
    auto* sustainParam = parameters.getRawParameterValue (sustainParamId);
    const float defaultRelease = 0.3f;
    if (attackParam != nullptr && decayParam != nullptr && sustainParam != nullptr)
    {
        float sustainNormalized = (*sustainParam) / 100.0f;
        voiceManager.setEnvelopeParameters (*attackParam, *decayParam, sustainNormalized, defaultRelease);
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
        float nordValue = static_cast<float> (*filterCutoffParam);
        baseCutoff = 20.0f * std::pow (1000.0f, nordValue / 127.0f);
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
    
    // Mod Wheel → Filter (Minimoog: только при включённом тумблере Filter Modulation и через MOD MIX)
    auto* filterModToggleParam = parameters.getRawParameterValue (filterModToggleParamId);
    if (filterModToggleParam != nullptr && modWheelParam != nullptr && modMixParam != nullptr
        && (*filterModToggleParam) > 0.5f)
    {
        float modAmount = static_cast<float> (*modWheelParam) * static_cast<float> (*modMixParam);
        lfoModulation += lfoValue * modAmount * baseCutoffTracked * 0.5f;
    }
    
    // Apply ADSR envelope modulation to filter cutoff
    // Envelope goes from 0.0 to 1.0, so we can modulate cutoff up or down
    // Positive modulation: envelope opens filter (increases cutoff)
    float adsrModulation = (avgEnvelope - 0.5f) * adsrToFilterAmount * baseCutoffTracked * 0.8f;  // Max 80% modulation
    
    float modulatedCutoff = baseCutoffTracked + lfoModulation + adsrModulation;
    modulatedCutoff = juce::jlimit (20.0f, 20000.0f, modulatedCutoff);
    filter.setCutoffFrequency (modulatedCutoff);
    float resonanceParam = (filterResonanceParam != nullptr) ? filterResonanceParam->load() : 0.5f;
    float resonance = 0.1f + resonanceParam * 0.99f;  // Map 0..10 to ~0.1..1.0 (safe Q)
    filter.setResonance (resonance);
    
    // Render polyphonic voices
    float baseAmplitude = (amplitudeParam != nullptr) ? static_cast<float> (*amplitudeParam) : 0.7f;
    
    // Render all voices
    voiceManager.renderNextBlock (buffer, 0, buffer.getNumSamples());
    
    // Apply amplitude scaling
    buffer.applyGain (baseAmplitude);
    
    // Apply filter (Drive/Pan removed from Modifier)
    filter.processBlock (buffer, 0, buffer.getNumSamples());
    
    // Apply master volume: шкала 0–10 как в Minimoog; на 10 — достаточная громкость (gain до ~3)
    auto* masterVolumeParam = parameters.getRawParameterValue (masterVolumeParamId);
    if (masterVolumeParam != nullptr)
    {
        float vol = masterVolumeParam->load();
        float gain = (vol <= 0.0f) ? 0.0f : (vol / 10.0f * 5.0f);  // max gain 5.0 при vol=10 для достаточной громкости
        buffer.applyGain (gain);
    }

    // Мягкое ограничение выхода, чтобы не было перегрузки при нажатии на виртуальную клавиатуру
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* ptr = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            ptr[i] = std::tanh (ptr[i]);
    }

    // Пиковый уровень для индикатора (быстрый подъём, плавное затухание)
    float peak = buffer.getMagnitude (0, 0, buffer.getNumSamples());
    if (buffer.getNumChannels() > 1)
        peak = juce::jmax (peak, buffer.getMagnitude (1, 0, buffer.getNumSamples()));
    float oldLevel = outputLevel.load();
    outputLevel.store (peak > oldLevel ? peak : juce::jmax (0.0f, oldLevel * 0.92f));
    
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
    // Save plugin state (parameters)
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ModularSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Restore plugin state
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    
    if (xmlState.get() != nullptr)
    {
        if (xmlState->hasTagName (parameters.state.getType()))
        {
            parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
        }
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ModularSynthAudioProcessor();
}


/*
  ==============================================================================

    SynthVoice.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Oscillator.h"
#include "ADSREnvelope.h"

//==============================================================================
/**
    Represents a single voice in the polyphonic synthesizer.
    
    Each voice has its own oscillator and envelope, allowing multiple notes
    to play simultaneously.
    
    Thread-safe: All operations are lock-free and allocation-free.
*/
class SynthVoice
{
public:
    //==============================================================================
    SynthVoice();
    ~SynthVoice() = default;

    //==============================================================================
    /** Prepare the voice for playback at the given sample rate. */
    void prepare (double sampleRate);

    /** Start playing a note. */
    void noteOn (int noteNumber, float velocity);

    /** Stop playing the current note. */
    void noteOff();

    /** Check if the voice is currently active (playing or releasing). */
    bool isActive() const;

    /** Get the MIDI note number currently playing. */
    int getNoteNumber() const { return currentNoteNumber; }

    //==============================================================================
    /** Render the next sample. Returns 0.0 if voice is inactive. */
    float renderNextSample();

    //==============================================================================
    // Access to components for parameter updates
    Oscillator& getOscillator() { return oscillator; }
    Oscillator& getOscillator2() { return oscillator2; }
    Oscillator& getOscillator3() { return oscillator3; }
    ADSREnvelope& getEnvelope() { return envelope; }
    /** Filter envelope (для модуляции фильтра CONTOUR); среднее по голосам используется в getAverageEnvelopeValue(). */
    ADSREnvelope& getFilterEnvelope() { return filterEnvelope; }
    
    /** Set the mix level for oscillator 2 (0.0 = only osc1, 1.0 = only osc2, 0.5 = equal mix). */
    void setOsc2Mix (float mix) { osc2Mix = juce::jlimit (0.0f, 1.0f, mix); }
    /** Set the mix level for oscillator 3 (Minimoog-style mixer). */
    void setOsc3Mix (float mix) { osc3Mix = juce::jlimit (0.0f, 1.0f, mix); }
    
    /** Set the frequency offset for oscillator 1 (in semitones). */
    void setOsc1Frequency (float semitones) { osc1Frequency = juce::jlimit (-12.0f, 12.0f, semitones); }
    /** Frequency Sync: when true, OSC-2 and OSC-3 match OSC-1 pitch; when false, use Coarse detune. */
    void setOsc1Sync (bool syncOn) { osc1Sync = syncOn; }
    /** Coarse: detune oscillator 2 (semitones); ignored when Frequency Sync is on. */
    void setOsc2Detune (float semitones) { osc2Detune = semitones; }
    /** Coarse: detune oscillator 3 (semitones); ignored when Frequency Sync is on. */
    void setOsc3Detune (float semitones) { osc3Detune = semitones; }
    
    /** Footage для осциллятора (Minimoog 32′–2′): 0=32′, 1=16′, 2=8′, 3=4′, 4=2′. */
    void setOsc1Footage (int footage) { osc1Footage = juce::jlimit (0, 4, footage); }
    void setOsc2Footage (int footage) { osc2Footage = juce::jlimit (0, 4, footage); }
    void setOsc3Footage (int footage) { osc3Footage = juce::jlimit (0, 4, footage); }
    
    /** Время портаменто (глайда) в мс; 0 = выкл. */
    void setGlideTimeMs (float ms) { glideTimeMs = juce::jlimit (0.0f, 2000.0f, ms); }
    
    /** TUNE — сдвиг высоты первого осциллятора в полутонах (Minimoog CONTROLLERS). */
    void setTune (float semitones) { tuneSemitones = juce::jlimit (-12.0f, 12.0f, semitones); }
    
    /** Частота LFO для модуляции высоты (вибрато / Mod Wheel), Hz. */
    void setPitchLfoRate (float hz) { pitchLfoRateHz = juce::jlimit (0.1f, 20.0f, hz); }
    
    /** Глубина модуляции высоты (вибрато + Mod Wheel при Osc Mod): 0 = выкл, 1 = макс. */
    void setPitchLfoDepth (float depth) { pitchLfoDepth = juce::jlimit (0.0f, 1.0f, depth); }
    
    /** Уровень суб-осциллятора (октава ниже, синус), 0..1. */
    void setSubOscMix (float mix) { subOscMix = juce::jlimit (0.0f, 1.0f, mix); }

    /** Чувствительность к velocity (0 = игнор, 1 = полная): уровень ноты = (1 - amt) + amt * velocity. */
    void setVelocityAmount (float amt) { velocityAmount = juce::jlimit (0.0f, 1.0f, amt); }

    /** Pitch bend (-1..1, amount in semitones from pitchBendRange). */
    void setPitchBend (float bend) { pitchBend = juce::jlimit (-1.0f, 1.0f, bend); }
    /** Pitch Bend Range: 2–24 полутонов (сила колеса BEND). */
    void setPitchBendRange (float rangeSt) { pitchBendRange = juce::jlimit (2.0f, 24.0f, rangeSt); }

private:
    //==============================================================================
    Oscillator oscillator;
    Oscillator oscillator2;
    Oscillator oscillator3;  // Third oscillator (Minimoog-style)
    ADSREnvelope envelope;       // Loudness (VCA): Attack — объём увеличивается; Decay — затухает при удержании; Sustain — уровень до отпускания
    ADSREnvelope filterEnvelope; // Filter (CONTOUR): модуляция среза фильтра (Attack, Decay, Sustain из блока FILTER)
    
    int currentNoteNumber = -1;  // -1 means inactive
    double currentFrequency = 0.0;
    double sampleRate = 44100.0;
    
    // Oscillator 1 frequency offset (semitones)
    float osc1Frequency = 0.0f;
    bool osc1Sync = false;  // Frequency Sync: when true, OSC-2 and OSC-3 = OSC-1 pitch; when false, use Coarse
    // Oscillator 2 parameters
    float osc2Mix = 0.0f;
    float osc2Detune = 0.0f;
    int osc1Footage = 1;  // 0=32′, 1=16′, 2=8′, 3=4′, 4=2′
    int osc2Footage = 1;
    // Oscillator 3 parameters (Minimoog mixer)
    float osc3Mix = 0.0f;
    float osc3Detune = 0.0f;
    int osc3Footage = 1;
    
    // Портаменто и суб-осциллятор
    float glideTimeMs = 0.0f;
    double targetFrequency = 0.0;
    float subOscMix = 0.0f;
    double subPhase = 0.0;

    // Velocity sensitivity
    float currentVelocity = 1.0f;   // сохраняем при noteOn
    float velocityAmount = 0.0f;    // 0 = игнор, 1 = полная чувствительность

    // Pitch bend (-1..1), range 2–24 semitones (pitchBendRange)
    float pitchBend = 0.0f;
    float pitchBendRange = 2.0f;
    
    // TUNE (Minimoog CONTROLLERS): сдвиг высоты осциллятора 1 в полутонах
    float tuneSemitones = 0.0f;
    
    // LFO для модуляции высоты (вибрато + Mod Wheel при Osc Mod)
    float pitchLfoRateHz = 5.0f;
    float pitchLfoDepth = 0.0f;
    double pitchLfoPhase = 0.0;
    
    // Helper method
    double midiNoteToFrequency (int noteNumber);
};

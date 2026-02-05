/*
  ==============================================================================

    VoiceManager.h
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "SynthVoice.h"
#include <vector>

//==============================================================================
/**
    Manages multiple voices for polyphonic synthesis.
    
    Implements voice allocation with "steal oldest" algorithm when all voices
    are in use. Supports up to 16 voices (configurable).
    
    Thread-safe: All operations are lock-free and allocation-free in audio thread.
*/
class VoiceManager
{
public:
    //==============================================================================
    VoiceManager (int maxVoices = 16);
    ~VoiceManager() = default;

    //==============================================================================
    /** Prepare all voices for playback. */
    void prepare (double sampleRate);

    /** Start playing a note. Returns true if voice was allocated. */
    bool noteOn (int noteNumber, float velocity);
    
    /** Set envelope parameters for all voices (Loudness / VCA: Attack — объём увеличивается; Decay — затухает при удержании; Sustain — уровень до отпускания). */
    void setEnvelopeParameters (double attack, double decay, float sustain, double release);
    /** Set filter envelope parameters for all voices (для модуляции фильтра CONTOUR; Attack, Decay, Sustain из блока FILTER). */
    void setFilterEnvelopeParameters (double attack, double decay, float sustain, double release);

    /** Set pitch bend for all voices (-1..1, amount in semitones from setPitchBendRange). */
    void setPitchBend (float bend);
    /** Pitch Bend Range: сила изменения высоты колеса BEND (2–24 полутонов). */
    void setPitchBendRange (float rangeSemitones);

    /** TUNE: сдвиг высоты первого осциллятора в полутонах (Minimoog CONTROLLERS). */
    void setTune (float semitones);

    /** Osc 1 Frequency: сдвиг частоты осциллятора 1 в полутонах. */
    void setOsc1Frequency (float semitones);

    /** Osc 1 SYNC: при включении — сброс фазы осциллятора при note-on. */
    void setOsc1Sync (bool syncOn);

    /** Частота LFO модуляции высоты (вибрато / Mod Wheel), Hz. */
    void setPitchLfoRate (float hz);

    /** Глубина модуляции высоты (вибрато + Mod Wheel при Osc Mod), 0..1. */
    void setPitchLfoDepth (float depth);

    /** Unison: stack multiple voices per note (with detune). */
    void setUnison (bool on);
    /** Voice detune amount in cents (for unison). */
    void setVoiceDetune (float cents);
    /** Polyphonic mode: when false, mono (one note at a time). */
    void setPolyphonic (bool poly);

    /** Stop playing a note. */
    void noteOff (int noteNumber);

    /** Stop all voices immediately. */
    void allNotesOff();

    //==============================================================================
    /** Render the next block of samples. */
    void renderNextBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    //==============================================================================
    /** Get average filter envelope value from all active voices (for filter CONTOUR modulation). */
    float getAverageEnvelopeValue();

    //==============================================================================
    /** Get access to all voices (for parameter updates). */
    std::vector<SynthVoice>& getVoices() { return voices; }

private:
    //==============================================================================
    std::vector<SynthVoice> voices;
    int maxVoices;
    
    // Output section: unison, voice detune, polyphonic mode
    bool unisonOn = false;
    float voiceDetuneCents = 5.0f;
    bool polyphonicOn = true;
    
    // Voice allocation tracking
    int findFreeVoice();
    int findVoicePlayingNote (int noteNumber);
    int findOldestVoice();
};

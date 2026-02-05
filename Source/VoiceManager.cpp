/*
  ==============================================================================

    VoiceManager.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "VoiceManager.h"

//==============================================================================
VoiceManager::VoiceManager (int maxVoices)
    : maxVoices (maxVoices)
{
    voices.resize (maxVoices);
}

//==============================================================================
void VoiceManager::prepare (double sampleRate)
{
    for (auto& voice : voices)
        voice.prepare (sampleRate);
}

bool VoiceManager::noteOn (int noteNumber, float velocity)
{
    // First, check if note is already playing (re-trigger same note)
    int existingVoice = findVoicePlayingNote (noteNumber);
    if (existingVoice >= 0)
    {
        voices[existingVoice].noteOn (noteNumber, velocity);
        return true;
    }
    
    // Mono mode (polyphonic off): release all other notes before allocating
    if (! polyphonicOn)
        allNotesOff();
    
    // Find a free voice
    int freeVoice = findFreeVoice();
    
    if (freeVoice >= 0)
    {
        voices[freeVoice].noteOn (noteNumber, velocity);
        return true;
    }
    
    // All voices in use - steal oldest
    int oldestVoice = findOldestVoice();
    if (oldestVoice >= 0)
    {
        voices[oldestVoice].noteOn (noteNumber, velocity);
        return true;
    }
    
    return false;
}

void VoiceManager::setEnvelopeParameters (double attack, double decay, float sustain, double release)
{
    for (auto& voice : voices)
    {
        voice.getEnvelope().setAttack (attack);
        voice.getEnvelope().setDecay (decay);
        voice.getEnvelope().setSustain (sustain);
        voice.getEnvelope().setRelease (release);
    }
}

void VoiceManager::setFilterEnvelopeParameters (double attack, double decay, float sustain, double release)
{
    for (auto& voice : voices)
    {
        voice.getFilterEnvelope().setAttack (attack);
        voice.getFilterEnvelope().setDecay (decay);
        voice.getFilterEnvelope().setSustain (sustain);
        voice.getFilterEnvelope().setRelease (release);
    }
}

void VoiceManager::setPitchBend (float bend)
{
    for (auto& voice : voices)
        voice.setPitchBend (bend);
}

void VoiceManager::setPitchBendRange (float rangeSemitones)
{
    for (auto& voice : voices)
        voice.setPitchBendRange (rangeSemitones);
}

void VoiceManager::setTune (float semitones)
{
    for (auto& voice : voices)
        voice.setTune (semitones);
}

void VoiceManager::setOsc1Frequency (float semitones)
{
    for (auto& voice : voices)
        voice.setOsc1Frequency (semitones);
}

void VoiceManager::setOsc1Sync (bool syncOn)
{
    for (auto& voice : voices)
        voice.setOsc1Sync (syncOn);
}

void VoiceManager::setUnison (bool on)
{
    unisonOn = on;
}

void VoiceManager::setVoiceDetune (float cents)
{
    voiceDetuneCents = juce::jlimit (0.0f, 50.0f, cents);
}

void VoiceManager::setPolyphonic (bool poly)
{
    polyphonicOn = poly;
}

void VoiceManager::setPitchLfoRate (float hz)
{
    for (auto& voice : voices)
        voice.setPitchLfoRate (hz);
}

void VoiceManager::setPitchLfoDepth (float depth)
{
    for (auto& voice : voices)
        voice.setPitchLfoDepth (depth);
}

void VoiceManager::noteOff (int noteNumber)
{
    int voiceIndex = findVoicePlayingNote (noteNumber);
    if (voiceIndex >= 0)
        voices[voiceIndex].noteOff();
}

void VoiceManager::allNotesOff()
{
    for (auto& voice : voices)
        voice.noteOff();
}

//==============================================================================
void VoiceManager::renderNextBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    auto* channelData = buffer.getWritePointer (0, startSample);
    
    // Mix all active voices
    for (int sample = 0; sample < numSamples; ++sample)
    {
        float output = 0.0f;
        
        for (auto& voice : voices)
        {
            if (voice.isActive())
                output += voice.renderNextSample();
        }
        
        channelData[sample] = output;
    }
    
    // Copy to other channels if stereo
    if (buffer.getNumChannels() > 1)
    {
        buffer.copyFrom (1, startSample, buffer, 0, startSample, numSamples);
    }
}

float VoiceManager::getAverageEnvelopeValue()
{
    float totalEnvelope = 0.0f;
    int activeCount = 0;
    
    for (auto& voice : voices)
    {
        if (voice.isActive())
        {
            totalEnvelope += voice.getFilterEnvelope().getCurrentValue();
            activeCount++;
        }
    }
    
    return activeCount > 0 ? totalEnvelope / static_cast<float> (activeCount) : 0.0f;
}

//==============================================================================
int VoiceManager::findFreeVoice()
{
    for (size_t i = 0; i < voices.size(); ++i)
    {
        if (! voices[i].isActive())
            return static_cast<int> (i);
    }
    return -1;
}

int VoiceManager::findVoicePlayingNote (int noteNumber)
{
    for (size_t i = 0; i < voices.size(); ++i)
    {
        if (voices[i].getNoteNumber() == noteNumber && voices[i].isActive())
            return static_cast<int> (i);
    }
    return -1;
}

int VoiceManager::findOldestVoice()
{
    // Simple implementation: return first active voice
    // In a more sophisticated implementation, we could track voice age
    for (size_t i = 0; i < voices.size(); ++i)
    {
        if (voices[i].isActive())
            return static_cast<int> (i);
    }
    return -1;
}

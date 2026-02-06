/*
  ==============================================================================

    SynthVoice.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "SynthVoice.h"
#include <cmath>

//==============================================================================
SynthVoice::SynthVoice()
{
}

//==============================================================================
void SynthVoice::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    oscillator.prepare (sampleRate);
    oscillator2.prepare (sampleRate);
    oscillator3.prepare (sampleRate);
    envelope.prepare (sampleRate);
    filterEnvelope.prepare (sampleRate);
}

void SynthVoice::noteOn (int noteNumber, float velocity)
{
    bool wasActive = (currentNoteNumber >= 0);
    currentNoteNumber = noteNumber;
    currentVelocity = juce::jlimit (0.0f, 1.0f, velocity);
    targetFrequency = midiNoteToFrequency (noteNumber);
    
    // Портаменто только при переключении с предыдущей ноты; иначе — сразу целевая частота
    if (glideTimeMs <= 0.0f || ! wasActive)
        currentFrequency = targetFrequency;
    
    double osc1Factor = std::pow (2.0, static_cast<double> (osc1Footage) - 1.0);
    double osc1Freq = currentFrequency * osc1Factor * std::pow (2.0, static_cast<double> (osc1Frequency) / 12.0);
    oscillator.setFrequency (osc1Freq);
    oscillator.reset();
    double osc2Freq, osc3Freq;
    if (osc1Sync)
    {
        osc2Freq = osc3Freq = osc1Freq;
    }
    else
    {
        double osc2Factor = std::pow (2.0, static_cast<double> (osc2Footage) - 1.0);
        double osc3Factor = std::pow (2.0, static_cast<double> (osc3Footage) - 1.0);
        osc2Freq = currentFrequency * osc2Factor * std::pow (2.0, osc2Detune / 12.0);
        osc3Freq = currentFrequency * osc3Factor * std::pow (2.0, osc3Detune / 12.0);
    }
    oscillator2.setFrequency (osc2Freq);
    oscillator2.reset();
    oscillator3.setFrequency (osc3Freq);
    oscillator3.reset();
    
    subPhase = 0.0;
    envelope.noteOn();
    filterEnvelope.noteOn();
}

void SynthVoice::noteOff()
{
    envelope.noteOff();
    filterEnvelope.noteOff();
}

bool SynthVoice::isActive() const
{
    return currentNoteNumber >= 0 && envelope.isActive();
}

//==============================================================================
double SynthVoice::midiNoteToFrequency (int noteNumber)
{
    // A4 (MIDI 69) = 440 Hz; сдвиг на 2 октавы вниз (93 вместо 69), чтобы C3 звучал на правильной высоте
    return 440.0 * std::pow (2.0, (noteNumber - 93) / 12.0);
}

float SynthVoice::renderNextSample()
{
    if (! isActive())
        return 0.0f;

    // Портаменто
    if (glideTimeMs > 0.0f && std::abs (currentFrequency - targetFrequency) > 0.1)
    {
        double tauSamples = (glideTimeMs * 0.001) * sampleRate;
        double coeff = 1.0 - std::exp (-1.0 / juce::jmax (1.0, tauSamples * 0.01));
        currentFrequency += (targetFrequency - currentFrequency) * coeff;
    }
    // TUNE (Minimoog): сдвиг высоты первого осциллятора
    double tunedBaseFreq = currentFrequency * std::pow (2.0, static_cast<double> (tuneSemitones) / 12.0);
    double effectiveFreq = tunedBaseFreq * std::pow (2.0, static_cast<double> (pitchBend) * static_cast<double> (pitchBendRange) / 12.0);
    // LFO модуляция высоты (вибрато + Mod Wheel при Osc Mod)
    const double twoPi = juce::MathConstants<double>::twoPi;
    pitchLfoPhase += twoPi * static_cast<double> (pitchLfoRateHz) / sampleRate;
    while (pitchLfoPhase >= twoPi) pitchLfoPhase -= twoPi;
    while (pitchLfoPhase < 0.0) pitchLfoPhase += twoPi;
    double lfoValue = std::sin (pitchLfoPhase);
    double pitchModSemitones = static_cast<double> (pitchLfoDepth) * lfoValue * 7.0;  // ±7 полутонов (0–127 как у классических синтов)
    effectiveFreq *= std::pow (2.0, pitchModSemitones / 12.0);
    double osc1Factor = std::pow (2.0, static_cast<double> (osc1Footage) - 1.0);
    double osc2Factor = std::pow (2.0, static_cast<double> (osc2Footage) - 1.0);
    double osc3Factor = std::pow (2.0, static_cast<double> (osc3Footage) - 1.0);

    double osc1Freq = effectiveFreq * osc1Factor * std::pow (2.0, static_cast<double> (osc1Frequency) / 12.0);
    oscillator.setFrequency (osc1Freq);
    if (osc1Sync)
    {
        oscillator2.setFrequency (osc1Freq);
        oscillator3.setFrequency (osc1Freq);
    }
    else
    {
        oscillator2.setFrequency (effectiveFreq * osc2Factor * std::pow (2.0, osc2Detune / 12.0));
        oscillator3.setFrequency (effectiveFreq * osc3Factor * std::pow (2.0, osc3Detune / 12.0));
    }

    float osc1Output = oscillator.getNextSample();
    float osc2Output = oscillator2.getNextSample();
    float osc3Output = oscillator3.getNextSample();

    float totalOscMix = osc2Mix + osc3Mix;
    float osc1Level = totalOscMix >= 1.0f ? 0.0f : (1.0f - totalOscMix);
    float output = osc1Output * osc1Level + osc2Output * osc2Mix + osc3Output * osc3Mix;

    if (subOscMix > 0.0f)
    {
        output += subOscMix * 0.5f * static_cast<float> (std::sin (subPhase));
        double subFreq = tunedBaseFreq * 0.5 * std::pow (2.0, static_cast<double> (pitchBend) * static_cast<double> (pitchBendRange) / 12.0);
        subPhase += 2.0 * juce::MathConstants<double>::pi * subFreq / sampleRate;
        const double twoPi = juce::MathConstants<double>::twoPi;
        while (subPhase >= twoPi)
            subPhase -= twoPi;
        while (subPhase < 0.0)
            subPhase += twoPi;
    }

    filterEnvelope.getNextSample();  // advance filter envelope (getAverageEnvelopeValue uses its current value)
    float envelopeValue = envelope.getNextSample();
    output *= envelopeValue;
    output *= (1.0f - velocityAmount + velocityAmount * currentVelocity);

    if (! envelope.isActive())
        currentNoteNumber = -1;

    if (std::isnan (output) || ! std::isfinite (output) || std::abs (output) > 10.0f)
        return 0.0f;
    return output;
}

/*
  ==============================================================================

    Oscillator.cpp
    Created: 23 Jan 2026
    Author: ModularSynth Team

  ==============================================================================
*/

#include "Oscillator.h"

//==============================================================================
Oscillator::Oscillator()
{
    reset();
}

//==============================================================================
void Oscillator::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    phaseIncrement = 0.0;
    
    if (!sineTableInitialized)
        initializeSineTable();
    
    if (!blepTableInitialized)
        initializeBlepTable();
}

void Oscillator::setWaveform (Waveform waveform)
{
    currentWaveform = waveform;
}

void Oscillator::setFrequency (double frequencyHz)
{
    // Calculate phase increment: frequency / sampleRate gives us how much
    // to advance the phase each sample
    phaseIncrement = frequencyHz / sampleRate;
    
    // Clamp to Nyquist frequency to prevent aliasing
    if (phaseIncrement > 0.5)
        phaseIncrement = 0.5;
}

void Oscillator::setAmplitude (float newAmplitude)
{
    amplitude = juce::jlimit (0.0f, 1.0f, newAmplitude);
}

void Oscillator::reset()
{
    // Старт с нулевой фазы (zero-crossing), чтобы не было щелчка при note-on:
    // при phase=0 пила/квадрат/треугольник дают ±1 → скачок от тишины = удар
    switch (currentWaveform)
    {
        case Waveform::Sine:
            phase = 0.0;      // sin(0) = 0
            break;
        case Waveform::Sawtooth:
            phase = 0.5;      // 2*0.5 - 1 = 0
            break;
        case Waveform::Square:
            phase = 0.5;      // нет нуля; старт с середины — envelope смягчит
            break;
        case Waveform::Triangle:
            phase = 0.25;     // 4*0.25 - 1 = 0
            break;
        case Waveform::Mixed:
            phase = 0.5;
            break;
        default:
            phase = 0.0;
            break;
    }
    lastPhase = phase;
    resetFlag = true;
}

//==============================================================================
void Oscillator::initializeSineTable()
{
    for (int i = 0; i < sineTableSize; ++i)
    {
        double angle = juce::MathConstants<double>::twoPi * i / sineTableSize;
        sineTable[i] = static_cast<float> (std::sin (angle));
    }
    sineTableInitialized = true;
}

void Oscillator::initializeBlepTable()
{
    // Generate BLEP table using integrated sinc function
    // This creates a band-limited step function for anti-aliasing
    for (int i = 0; i < blepTableSize; ++i)
    {
        double t = static_cast<double> (i) / blepTableSize;
        
        // Integrated sinc function approximation
        if (t < 1.0)
        {
            double x = juce::MathConstants<double>::pi * t;
            blepTable[i] = static_cast<float> (t - (std::sin (x) / juce::MathConstants<double>::pi));
        }
        else
        {
            blepTable[i] = static_cast<float> (t - 1.0);
        }
    }
    blepTableInitialized = true;
}

float Oscillator::lookupSine (double phaseValue)
{
    // Wrap phase to [0, 1)
    while (phaseValue >= 1.0)
        phaseValue -= 1.0;
    while (phaseValue < 0.0)
        phaseValue += 1.0;
    
    // Linear interpolation in wavetable
    double index = phaseValue * sineTableSize;
    int index0 = static_cast<int> (index) % sineTableSize;
    int index1 = (index0 + 1) % sineTableSize;
    double fraction = index - static_cast<int> (index);
    
    return static_cast<float> (sineTable[index0] * (1.0 - fraction) + sineTable[index1] * fraction);
}

float Oscillator::polyBlep (double t)
{
    // PolyBLEP algorithm for band-limited step function
    // t is the phase offset from the discontinuity (0 to 1)
    
    if (phaseIncrement == 0.0)
        return 0.0f;
    
    double dt = phaseIncrement;
    
    if (t < dt)
    {
        t /= dt;
        return static_cast<float> (t + t - t * t - 1.0);
    }
    else if (t > 1.0 - dt)
    {
        t = (t - 1.0) / dt;
        return static_cast<float> (t * t + t + t + 1.0);
    }
    
    return 0.0f;
}

//==============================================================================
float Oscillator::generateSine()
{
    return lookupSine (phase) * amplitude;
}

float Oscillator::generateSawtooth()
{
    // Generate sawtooth: phase goes from 0 to 1, output from -1 to 1
    double sawValue = 2.0 * phase - 1.0;
    
    // Apply BLEP correction for anti-aliasing
    float blepCorrection = polyBlep (phase);
    sawValue -= blepCorrection;
    
    return static_cast<float> (sawValue) * amplitude;
}

float Oscillator::generateSquare()
{
    // Generate square: output is 1.0 when phase < 0.5, -1.0 otherwise
    double squareValue = (phase < 0.5) ? 1.0 : -1.0;
    
    // Apply BLEP correction at both edges (0 and 0.5)
    float blepCorrection = polyBlep (phase);
    if (phase < phaseIncrement)
        squareValue += blepCorrection;
    else if (phase > 0.5 - phaseIncrement)
        squareValue -= polyBlep (phase - 0.5);
    
    return static_cast<float> (squareValue) * amplitude;
}

float Oscillator::generateTriangle()
{
    // Triangle с BLEP на углах (0 и 0.5) — чище звук, меньше алиасинга (как MINI V3)
    double triValue;
    if (phase < 0.5)
        triValue = 4.0 * phase - 1.0;
    else
        triValue = 3.0 - 4.0 * phase;
    if (phaseIncrement > 0.0)
    {
        if (phase < phaseIncrement)
            triValue += 4.0 * phaseIncrement * polyBlep (phase);
        else if (phase > 0.5 - phaseIncrement)
        {
            double t = phase - 0.5;
            if (t < 0.0) t += 1.0;  // polyBlep ожидает [0, 1)
            triValue += 8.0 * phaseIncrement * polyBlep (t);
        }
    }
    return static_cast<float> (triValue) * amplitude;
}

float Oscillator::generateMixed()
{
    // Minimoog: Saw + Square mixed
    return (generateSawtooth() + generateSquare()) * 0.5f;
}

//==============================================================================
float Oscillator::getNextSample()
{
    if (phaseIncrement == 0.0)
        return 0.0f;
    
    float output = 0.0f;
    
    switch (currentWaveform)
    {
        case Waveform::Sine:
            output = generateSine();
            break;
        case Waveform::Sawtooth:
            output = generateSawtooth();
            break;
        case Waveform::Square:
            output = generateSquare();
            break;
        case Waveform::Triangle:
            output = generateTriangle();
            break;
        case Waveform::Mixed:
            output = generateMixed();
            break;
        default:
            output = 0.0f;
            break;
    }
    
    // Advance phase
    lastPhase = phase;
    phase += phaseIncrement;
    
    // Wrap phase to [0, 1) — цикл на случай высокой частоты или накопленной ошибки
    while (phase >= 1.0)
        phase -= 1.0;
    while (phase < 0.0)
        phase += 1.0;
    
    return output;
}

void Oscillator::processBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    auto* channelData = buffer.getWritePointer (0, startSample);
    
    for (int i = 0; i < numSamples; ++i)
    {
        channelData[i] = getNextSample();
    }
    
    // Copy to other channels if stereo
    if (buffer.getNumChannels() > 1)
    {
        buffer.copyFrom (1, startSample, buffer, 0, startSample, numSamples);
    }
}

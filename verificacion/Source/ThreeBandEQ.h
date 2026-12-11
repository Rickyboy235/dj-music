#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>

// Tres filtros en serie, con memoria independiente para cada canal estéreo.
class ThreeBandEQ final
{
public:
    enum Band { bass = 0, mid = 1, treble = 2 };
    void setGain(Band band, float decibels);
    void prepare(double sampleRate);
    void process(juce::AudioBuffer<float>& buffer, int count);

private:
    void updateCoefficients();
    std::array<std::atomic<float>, 3> requestedDb {};
    std::array<juce::SmoothedValue<float>, 3> smoothDb;
    std::array<float, 3> lastDb {};
    std::array<std::array<juce::IIRFilter, 3>, 2> filters;
    double rate = 48000.0;
    int untilUpdate = 0;
};

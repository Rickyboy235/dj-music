#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <vector>

// Dos emisores virtuales preservan el contenido estereo. Solo el hilo de audio
// modifica filtros e historial. La UI publica objetivos atomicos.
class SpatialProcessor
{
public:
    void prepare(double sampleRate);
    void process(juce::AudioBuffer<float>& buffer, int start, int count);
    void setEnabled(bool value) { enabled.store(value); }
    bool isEnabled() const { return enabled.load(); }
    void setMix(float value);
    float getMix() const { return mix.load(); }
    void setPeriod(float seconds);
    float getPeriod() const { return period.load(); }
    void setAngle(float degrees);
    float getAngle() const { return angle.load(); }
    void setWidth(float degrees);
    float getWidth() const { return width.load(); }
    void setOrbit(bool value) { orbit.store(value); }
    bool getOrbit() const { return orbit.load(); }
    void setReverse(bool value) { reverse.store(value); }
    bool getReverse() const { return reverse.load(); }
    float currentAngle() const { return displayAngle.load(); }
    juce::var state() const;
    void restore(const juce::var&);
private:
    void updateFilters();
    double rate = 44100.0, phase = 0.0, phaseDecay = 0.0;
    float lastAngle = 0;
    int taps = 0, cursor = 0, control = 0;
    std::vector<float> table;
    std::array<std::vector<float>, 2> history;
    std::array<std::vector<float>, 4> filters;
    juce::SmoothedValue<float> wet, rotationSpeed, centre, spread;
    std::atomic<bool> enabled { false }, orbit { true }, reverse { false };
    std::atomic<float> mix { 0.8f }, period { 12.0f }, angle { 0.0f }, width { 60.0f }, displayAngle { 0.0f };
};

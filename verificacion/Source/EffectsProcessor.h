#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <array>
#include <vector>

// La interfaz publica objetivos atomicos. Los filtros, retardos y reverberadores
// pertenecen exclusivamente al hilo de audio; prepare reserva toda la memoria.
class EffectsProcessor
{
public:
    enum FilterMode { off = 0, lowPass = 1, highPass = 2 };
    void prepare(double sampleRate, int maximumBlock);
    void process(juce::AudioBuffer<float>&, int start, int count);
    void setFilterMode(int mode) { filterMode.store(juce::jlimit(0, 2, mode)); }
    int getFilterMode() const { return filterMode.load(); }
    void setCutoff(float hz);
    float getCutoff() const { return cutoff.load(); }
    void setEchoEnabled(bool value) { echoOn.store(value); }
    bool isEchoEnabled() const { return echoOn.load(); }
    void setEchoTime(float milliseconds);
    float getEchoTime() const { return echoTime.load(); }
    void setFeedback(float value);
    float getFeedback() const { return feedback.load(); }
    void setEchoMix(float value);
    float getEchoMix() const { return echoMix.load(); }
    void setReverbEnabled(bool value) { reverbOn.store(value); }
    bool isReverbEnabled() const { return reverbOn.load(); }
    void setRoomSize(float value);
    float getRoomSize() const { return roomSize.load(); }
    void setDamping(float value);
    float getDamping() const { return damping.load(); }
    void setReverbMix(float value);
    float getReverbMix() const { return reverbMix.load(); }
    void resetSettings();
    juce::var state() const;
    void restore(const juce::var&);
private:
    float tap(int channel, float delay) const;
    void clearHistory();
    double rate = 0;
    int writeIndex = 0, coefficientCountdown = 0, delayFade = 0, delayFadeLength = 1;
    float currentDelay = 0, nextDelay = 0, echoDamping = 0, lastCutoff = -1;
    bool wasProcessing = false;
    std::array<float, 2> feedbackMemory {};
    std::array<std::vector<float>, 2> delayLine;
    std::array<juce::IIRFilter, 2> lowFilters, highFilters;
    // Dos reverberadores independientes evitan cancelar musica en contrafase.
    std::array<juce::Reverb, 2> rooms;
    juce::AudioBuffer<float> roomBuffer;
    juce::SmoothedValue<float> lowAmount, highAmount, echoAmount, roomAmount, feedbackGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> frequency;
    std::atomic<int> filterMode { off };
    std::atomic<bool> echoOn { false }, reverbOn { false }, resetPending { false };
    std::atomic<float> cutoff { 1000 }, echoTime { 350 }, feedback { 0.35f }, echoMix { 0.25f },
        roomSize { 0.45f }, damping { 0.5f }, reverbMix { 0.2f };
};

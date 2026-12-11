#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include "ThreeBandEQ.h"
#include "SpatialProcessor.h"
#include "EffectsProcessor.h"
#include "CrossfadeRamp.h"

// Mezcla dos fuentes sin depender de botones ni ventanas.
class DJMixer final : public juce::AudioSource
{
public:
    SpatialProcessor spatialA, spatialB;
    EffectsProcessor effectsA, effectsB;
    DJMixer(juce::AudioSource& a, juce::AudioSource& b, EffectsProcessor* finalEffects = nullptr)
        : sourceA(a), sourceB(b), postEffects(finalEffects) {}
    void setCrossfade(float value);
    // beginTransition se invoca desde el hilo de audio, antes de renderizar.
    void beginTransition(bool toB, double seconds, CrossfadeRamp::Curve curve, double delaySeconds = 0);
    void cancelTransition() { setCrossfade(crossfadePosition.load()); }
    float currentCrossfade() const { return crossfadePosition.load(); }
    float transitionProgress() const { return fadeProgress.load(); }
    bool transitionActive() const { return fadeActive.load(); }
    bool transitionWaiting() const { return fadeWaiting.load(); }
    void setVolumeA(float value);
    void setVolumeB(float value);
    void setMasterVolume(float value);
    void setEqA(ThreeBandEQ::Band band, float db) { eqA.setGain(band, db); }
    void setEqB(ThreeBandEQ::Band band, float db) { eqB.setGain(band, db); }
    bool consumeOverload() { return overload.exchange(false); }
    void prepareToPlay(int blockSize, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override;
    void releaseResources() override;

private:
    juce::AudioSource& sourceA;
    juce::AudioSource& sourceB;
    EffectsProcessor* const postEffects;
    juce::AudioBuffer<float> scratchA, scratchB;
    ThreeBandEQ eqA, eqB;
    std::atomic<bool> overload { false };
    // La interfaz escribe valores; el hilo de audio los lee sin modificar la UI.
    std::atomic<float> crossfade { 0.0f };
    std::atomic<unsigned> manualRevision { 0 };
    unsigned appliedRevision = 0;
    std::atomic<float> crossfadePosition { 0 }, fadeProgress { 0 };
    std::atomic<bool> fadeActive { false }, fadeWaiting { false };
    CrossfadeRamp ramp;
    CrossfadeRamp::Curve activeCurve = CrossfadeRamp::linear;
    double deviceRate = 44100;
    std::atomic<float> volumeA { 1.0f }, volumeB { 1.0f }, master { 0.7f };
    juce::SmoothedValue<float> smoothCrossfade, smoothVolumeA, smoothVolumeB, smoothMaster;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DJMixer)
};

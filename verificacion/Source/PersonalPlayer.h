#pragma once
#include "Deck.h"
#include "DJMixer.h"
#include "ListeningQueue.h"

class PersonalPlayer final : public juce::AudioSource
{
public:
    SpatialProcessor spatial;
    EffectsProcessor effects;
    ListeningQueue queue;
    std::function<void()> onChange;
    bool playNow(const juce::String& path);
    bool loadPaused(const juce::String& path);
    bool play();
    void pause();
    void stop();
    bool next();
    void enqueue(const juce::String& path, bool playNext);
    void replacePath(const juce::String& oldPath, const juce::String& newPath);
    void tick();
    bool isPlaying() const { return playing; }
    bool isTransitioning() const { return fading; }
    const juce::String& currentPath() const { return current; }
    juce::String incomingPath() const { return (fading || prepared) ? reserved.path : juce::String(); }
    juce::var queueForPersistence() const;
    double position() const { return active().position(); }
    double duration() const { return active().duration(); }
    float transitionProgress() const { return fadeProgress; }
    void setFadeSeconds(double seconds) { fadeSeconds = juce::jlimit(0.0, 12.0, seconds); changed(); }
    double getFadeSeconds() const { return fadeSeconds; }
    void setRepeat(bool value) { repeat = value; changed(); }
    bool getRepeat() const { return repeat; }
    void setRepeatPaths(const juce::StringArray& paths) { repeatPaths = paths; }
    const juce::StringArray& getRepeatPaths() const { return repeatPaths; }
    void setOrder(PlaybackQueue::Mode mode) { order = mode; }
    PlaybackQueue::Mode getOrder() const { return order; }
    void setAnalyses(const AnalysisMap& data) { analyses = data; }
    void setEq(ThreeBandEQ::Band band, float db);
    float getEq(int band) const { return eq[static_cast<size_t>(band)]; }
    void setMasterVolume(float value) { mixer.setMasterVolume(value); }
    bool consumeOverload() { return mixer.consumeOverload(); }
    void prepareToPlay(int block, double rate) override { mixer.prepareToPlay(block, rate); spatial.prepare(rate); }
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override {
        mixer.getNextAudioBlock(info);
        if (info.buffer) spatial.process(*info.buffer, info.startSample, info.numSamples);
    }
    void releaseResources() override { mixer.releaseResources(); }
private:
    Deck& active() { return activeA ? a : b; }
    const Deck& active() const { return activeA ? a : b; }
    Deck& incoming() { return activeA ? b : a; }
    bool takePlayable(Deck& target, QueueEntry& entry, bool allowRepeat);
    void finishFade();
    void changed() { if (onChange) onChange(); }
    Deck a, b;
    DJMixer mixer { a, b, &effects };
    bool activeA = true, playing = false, fading = false, prepared = false, repeat = false;
    double fadeSeconds = 4.0, fadeStart = 0.0, fadeLength = 0.0;
    float fadeProgress = 0.0f;
    std::array<float, 3> eq {};
    QueueEntry reserved;
    juce::String current;
    juce::StringArray repeatPaths;
    PlaybackQueue::Mode order = PlaybackQueue::random;
    AnalysisMap analyses;
};

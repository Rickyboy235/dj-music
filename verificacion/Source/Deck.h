#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <memory>
#include <atomic>

// Un Deck representa un reproductor. A y B tendrán sus propios lectores y estado.
class Deck final : public juce::AudioSource
{
public:
    Deck();
    ~Deck() override;
    juce::Result load(const juce::File& file);
    bool play();
    bool playAfter(double seconds);
    bool setSpeed(double ratio);
    double speed() const { return requestedSpeed.load(); }
    bool isScheduled() const { return delayedSamples.load() > 0; }
    unsigned generation() const { return loadGeneration.load(); }
    void pause();
    void stop();
    bool isLoaded() const { return loaded.load(); }
    double position() const { return audiblePosition.load(); }
    double duration() const { return trackDuration.load(); }
    bool hasFinished() const { return finished.load(); }
    bool isPlaying() const { return playing.load(); }
    void seek(double seconds);
    void prepareToPlay(int blockSize, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override;
    void releaseResources() override;

private:
    juce::AudioFormatManager formats;
    juce::TimeSliceThread readThread { "Lectura de un deck" };
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource transport;
    juce::ResamplingAudioSource resampler { &transport, false, 2 };
    juce::CriticalSection renderLock;
    std::atomic<bool> loaded { false }, playing { false }, finished { false };
    std::atomic<double> audiblePosition { 0 }, trackDuration { 0 }, requestedSpeed { 1 };
    std::atomic<juce::int64> delayedSamples { 0 };
    std::atomic<unsigned> loadGeneration { 0 };
    double deviceRate = 44100;
    int maximumBlock = 512;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Deck)
};

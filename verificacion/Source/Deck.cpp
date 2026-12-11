#include "Deck.h"
#include <cmath>

Deck::Deck()
{
    formats.registerBasicFormats();
    readThread.startThread();
}

Deck::~Deck()
{
    transport.setSource(nullptr);
    readerSource.reset();
    readThread.stopThread(2000);
}

juce::Result Deck::load(const juce::File& file)
{
    if (!file.existsAsFile())
        return juce::Result::fail("El archivo ya no esta en su ubicacion original.");

    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0)
        return juce::Result::fail("No se pudo leer este archivo de audio.");

    // Primero validamos el archivo. Si falla, conservamos la canción anterior.
    const double sourceRate = reader->sampleRate;
    const double seconds = reader->lengthInSamples / sourceRate;
    auto next = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
    playing.store(false);
    transport.stop();
    const juce::ScopedLock lock(renderLock);
    transport.setSource(nullptr);
    readerSource = std::move(next);
    transport.setSource(readerSource.get(), 32768, &readThread, sourceRate);
    resampler.flushBuffers();
    requestedSpeed.store(1); audiblePosition.store(0); trackDuration.store(seconds);
    delayedSamples.store(0); finished.store(false); loaded.store(true); loadGeneration.fetch_add(1);
    return juce::Result::ok();
}

bool Deck::play()
{
    const juce::ScopedLock lock(renderLock);
    if (!isLoaded()) return false;
    if (position() >= duration()) seek(0);
    delayedSamples.store(0); finished.store(false); playing.store(true);
    transport.start();
    return true;
}

bool Deck::playAfter(double seconds)
{
    const juce::ScopedLock lock(renderLock);
    if (!isLoaded() || transport.isPlaying() || !std::isfinite(seconds) || seconds < 0 || seconds > 10) return false;
    if (position() >= duration()) seek(0);
    finished.store(false); playing.store(true);
    delayedSamples.store(static_cast<juce::int64>(std::llround(seconds * deviceRate)));
    return true;
}
bool Deck::setSpeed(double ratio)
{
    if (!std::isfinite(ratio) || ratio < 0.8 || ratio > 1.2 || isPlaying()) return false;
    const juce::ScopedLock lock(renderLock);
    transport.setPosition(position()); resampler.flushBuffers(); requestedSpeed.store(ratio); return true;
}
void Deck::seek(double seconds)
{
    if (!std::isfinite(seconds)) return;
    const juce::ScopedLock lock(renderLock);
    const double target = juce::jlimit(0.0,duration(),seconds);
    transport.setPosition(target); resampler.flushBuffers(); audiblePosition.store(target); finished.store(false);
}
void Deck::pause()
{
    playing.store(false); delayedSamples.store(0); transport.stop();
    const juce::ScopedLock lock(renderLock);
    transport.setPosition(position()); resampler.flushBuffers();
}
void Deck::stop()
{
    pause(); seek(0);
}
void Deck::prepareToPlay(int blockSize, double sampleRate)
{
    const juce::ScopedLock lock(renderLock);
    deviceRate = sampleRate; maximumBlock = juce::jmax(1,blockSize);
    resampler.setResamplingRatio(1);
    resampler.prepareToPlay(maximumBlock*2+16,sampleRate);
    delayedSamples.store(0);
}
void Deck::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    if (!info.buffer) return;
    const juce::ScopedLock lock(renderLock);
    if (!playing.load()) { transport.getNextAudioBlock(info); return; }
    int offset = 0;
    if (delayedSamples.load() > 0) {
        const int silence = static_cast<int>(juce::jmin<juce::int64>(delayedSamples.load(),info.numSamples));
        for (int c = 0; c < info.buffer->getNumChannels(); ++c) info.buffer->clear(c,info.startSample,silence);
        delayedSamples.fetch_sub(silence); offset = silence;
    }
    if (offset == info.numSamples) return;
    if (!transport.isPlaying()) transport.start();
    const double ratio = requestedSpeed.load();
    resampler.setResamplingRatio(ratio);
    while (offset < info.numSamples) {
        const int count = juce::jmin(maximumBlock,info.numSamples-offset);
        if (ratio == 1) transport.getNextAudioBlock({info.buffer,info.startSample+offset,count});
        else resampler.getNextAudioBlock({info.buffer,info.startSample+offset,count});
        const double nextPosition = juce::jmin(duration(),position()+count*ratio/deviceRate);
        audiblePosition.store(nextPosition);
        if (nextPosition >= duration()-1.0e-9) {
            finished.store(true); playing.store(false); offset += count;
            for (int c = 0; c < info.buffer->getNumChannels(); ++c) info.buffer->clear(c,info.startSample+offset,info.numSamples-offset);
            break;
        }
        offset += count;
    }
}
void Deck::releaseResources() { resampler.releaseResources(); }

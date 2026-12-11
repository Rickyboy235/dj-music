#include "DJMixer.h"

void DJMixer::setCrossfade(float value) {
    if (!std::isfinite(value)) return;
    crossfade.store(juce::jlimit(0.0f,1.0f,value)); manualRevision.fetch_add(1);
}
void DJMixer::beginTransition(bool toB,double seconds,CrossfadeRamp::Curve curve,double delaySeconds)
{
    appliedRevision = manualRevision.load(); activeCurve = curve;
    ramp.begin(currentCrossfade(),toB ? 1.0f : 0.0f,
        static_cast<juce::int64>(std::llround(juce::jlimit(0.05,60.0,seconds)*deviceRate)),
        static_cast<juce::int64>(std::llround(juce::jlimit(0.0,10.0,delaySeconds)*deviceRate)),curve);
    fadeActive.store(true); fadeProgress.store(0); fadeWaiting.store(delaySeconds > 0);
}
void DJMixer::setVolumeA(float value) { volumeA.store(juce::jlimit(0.0f, 1.0f, value)); }
void DJMixer::setVolumeB(float value) { volumeB.store(juce::jlimit(0.0f, 1.0f, value)); }
void DJMixer::setMasterVolume(float value) { master.store(juce::jlimit(0.0f, 1.0f, value)); }

void DJMixer::prepareToPlay(int blockSize, double sampleRate)
{
    const int size = juce::jmax(1, blockSize);
    deviceRate = sampleRate; ramp.cancel(); fadeActive.store(false); fadeWaiting.store(false);
    scratchA.setSize(2, size);
    scratchB.setSize(2, size);
    sourceA.prepareToPlay(size, sampleRate);
    sourceB.prepareToPlay(size, sampleRate);
    eqA.prepare(sampleRate);
    eqB.prepare(sampleRate);
    effectsA.prepare(sampleRate,size);
    effectsB.prepare(sampleRate,size);
    if (postEffects) postEffects->prepare(sampleRate,size);
    spatialA.prepare(sampleRate);
    spatialB.prepare(sampleRate);
    overload.store(false);
    // Las ganancias cambian gradualmente durante 20 ms para evitar saltos.
    for (auto* smoother : { &smoothCrossfade, &smoothVolumeA, &smoothVolumeB, &smoothMaster })
        smoother->reset(sampleRate, 0.02);
    smoothCrossfade.setCurrentAndTargetValue(crossfade.load());
    crossfadePosition.store(crossfade.load()); appliedRevision = manualRevision.load();
    smoothVolumeA.setCurrentAndTargetValue(volumeA.load());
    smoothVolumeB.setCurrentAndTargetValue(volumeB.load());
    smoothMaster.setCurrentAndTargetValue(master.load());
}

void DJMixer::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    if (info.buffer == nullptr) return;
    info.clearActiveBufferRegion();
    if (scratchA.getNumSamples() == 0) return;

    // Crossfader lineal: A pesa 1-x y B pesa x.
    if (manualRevision.load() != appliedRevision) {
        appliedRevision = manualRevision.load(); ramp.cancel(); activeCurve = CrossfadeRamp::linear;
        smoothCrossfade.setCurrentAndTargetValue(crossfadePosition.load());
        smoothCrossfade.setTargetValue(crossfade.load()); fadeActive.store(false); fadeWaiting.store(false);
    }
    smoothVolumeA.setTargetValue(volumeA.load());
    smoothVolumeB.setTargetValue(volumeB.load());
    smoothMaster.setTargetValue(master.load());

    // Si llega un bloque mayor de lo previsto, lo dividimos sin reservar memoria.
    bool clipped = false;
    for (int offset = 0; offset < info.numSamples;)
    {
        const int count = juce::jmin(scratchA.getNumSamples(), info.numSamples - offset);
        sourceA.getNextAudioBlock({ &scratchA, 0, count });
        sourceB.getNextAudioBlock({ &scratchB, 0, count });
        eqA.process(scratchA, count);
        eqB.process(scratchB, count);
        effectsA.process(scratchA, 0, count);
        effectsB.process(scratchB, 0, count);
        spatialA.process(scratchA, 0, count);
        spatialB.process(scratchB, 0, count);
        for (int sample = 0; sample < count; ++sample)
        {
            // Un mismo valor x mantiene complementarias ambas ganancias.
            // Limitamos pequeños errores de redondeo en las rampas.
            const bool automating = ramp.active();
            const float x = juce::jlimit(0.0f,1.0f,automating ? ramp.next() : smoothCrossfade.getNextValue());
            if (automating && !ramp.active()) smoothCrossfade.setCurrentAndTargetValue(x);
            const float gainA = activeCurve == CrossfadeRamp::equalPower ? std::cos(x*juce::MathConstants<float>::halfPi) : 1-x;
            const float gainB = activeCurve == CrossfadeRamp::equalPower ? std::sin(x*juce::MathConstants<float>::halfPi) : x;
            const float a = gainA * juce::jlimit(0.0f, 1.0f, smoothVolumeA.getNextValue());
            const float b = gainB * juce::jlimit(0.0f, 1.0f, smoothVolumeB.getNextValue());
            crossfadePosition.store(x);
            for (int channel = 0; channel < juce::jmin(2, info.buffer->getNumChannels()); ++channel)
            {
                const float mixed = scratchA.getSample(channel, sample) * a
                    + scratchB.getSample(channel, sample) * b;
                info.buffer->setSample(channel, info.startSample + offset + sample,
                    mixed);
            }
        }
        if (postEffects) postEffects->process(*info.buffer,info.startSample+offset,count);
        // El volumen general tambien controla las colas de eco y reverberacion.
        for (int sample = 0; sample < count; ++sample) {
            const float level = juce::jlimit(0.0f,1.0f,smoothMaster.getNextValue());
            for (int channel = 0; channel < juce::jmin(2,info.buffer->getNumChannels()); ++channel) {
                const int position = info.startSample+offset+sample;
                const float value = info.buffer->getSample(channel,position)*level;
                clipped = clipped || std::abs(value) > 1.0f;
                info.buffer->setSample(channel,position,value);
            }
        }
        offset += count;
    }
    fadeActive.store(ramp.active()); fadeWaiting.store(ramp.waiting()); fadeProgress.store(ramp.progress());
    if (clipped) overload.store(true);
}

void DJMixer::releaseResources()
{
    sourceA.releaseResources();
    sourceB.releaseResources();
}

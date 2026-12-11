#include "EffectsProcessor.h"
#include <cmath>

namespace {
float checked(float v, float lo, float hi, float fallback) { return std::isfinite(v) ? juce::jlimit(lo, hi, v) : fallback; }
}
void EffectsProcessor::setCutoff(float v) { cutoff.store(checked(v,20,20000,1000)); }
void EffectsProcessor::setEchoTime(float v) { echoTime.store(checked(v,50,1500,350)); }
void EffectsProcessor::setFeedback(float v) { feedback.store(checked(v,0,0.8f,0.35f)); }
void EffectsProcessor::setEchoMix(float v) { echoMix.store(checked(v,0,1,0.25f)); }
void EffectsProcessor::setRoomSize(float v) { roomSize.store(checked(v,0,1,0.45f)); }
void EffectsProcessor::setDamping(float v) { damping.store(checked(v,0,1,0.5f)); }
void EffectsProcessor::setReverbMix(float v) { reverbMix.store(checked(v,0,1,0.2f)); }

void EffectsProcessor::prepare(double sampleRate, int maximumBlock)
{
    rate = std::isfinite(sampleRate) && sampleRate >= 8000 && sampleRate <= 192000 ? sampleRate : 44100;
    for (auto& line : delayLine) line.assign(static_cast<size_t>(std::ceil(rate * 1.5)) + 4,0);
    roomBuffer.setSize(2,juce::jmax(1,maximumBlock));
    for (auto& room : rooms) { room.setSampleRate(rate); room.reset(); }
    for (auto* smoother : { &lowAmount, &highAmount, &echoAmount, &roomAmount, &feedbackGain }) {
        smoother->reset(rate,0.06); smoother->setCurrentAndTargetValue(0);
    }
    feedbackGain.setCurrentAndTargetValue(feedback.load());
    frequency.reset(rate,0.06); frequency.setCurrentAndTargetValue(juce::jmin(cutoff.load(),static_cast<float>(rate * 0.45)));
    currentDelay = nextDelay = static_cast<float>(rate * echoTime.load() / 1000.0);
    delayFadeLength = juce::jmax(1,static_cast<int>(rate * 0.05));
    echoDamping = static_cast<float>(1 - std::exp(-2 * juce::MathConstants<double>::pi * juce::jmin(6000.0,rate * 0.4) / rate));
    writeIndex = 0; delayFade = 0; coefficientCountdown = 0; lastCutoff = -1;
    clearHistory(); resetPending.store(false);
    wasProcessing = false;
}

void EffectsProcessor::clearHistory()
{
    for (auto& line : delayLine) std::fill(line.begin(),line.end(),0.0f);
    for (auto& filter : lowFilters) filter.reset();
    for (auto& filter : highFilters) filter.reset();
    for (auto& room : rooms) room.reset();
    feedbackMemory = {};
}
float EffectsProcessor::tap(int channel, float delay) const
{
    const auto& line = delayLine[static_cast<size_t>(channel)];
    float position = writeIndex - delay;
    if (position < 0) position += static_cast<float>(line.size());
    const int a = static_cast<int>(position), b = (a + 1) % static_cast<int>(line.size());
    return line[static_cast<size_t>(a)] + (position - a) * (line[static_cast<size_t>(b)] - line[static_cast<size_t>(a)]);
}

void EffectsProcessor::process(juce::AudioBuffer<float>& buffer, int start, int count)
{
    if (rate == 0 || buffer.getNumChannels() < 2 || count <= 0) return;
    juce::ScopedNoDenormals noDenormals;
    const int mode = filterMode.load();
    const bool echoEnabled = echoOn.load(), reverbEnabled = reverbOn.load();
    lowAmount.setTargetValue(mode == lowPass ? 1.0f : 0.0f);
    highAmount.setTargetValue(mode == highPass ? 1.0f : 0.0f);
    echoAmount.setTargetValue(echoEnabled ? echoMix.load() : 0.0f);
    roomAmount.setTargetValue(reverbEnabled ? reverbMix.load() : 0.0f);
    feedbackGain.setTargetValue(feedback.load());
    frequency.setTargetValue(juce::jmin(cutoff.load(),static_cast<float>(rate * 0.45)));
    if (mode == off && !echoEnabled && !reverbEnabled && !lowAmount.isSmoothing() && !highAmount.isSmoothing()
        && !echoAmount.isSmoothing() && !roomAmount.isSmoothing()) {
        const bool requestedReset = resetPending.exchange(false);
        if (wasProcessing || requestedReset) clearHistory();
        wasProcessing = false;
        return; // Bypass exacto y sin calcular reverberacion de efectos apagados.
    }
    wasProcessing = true;
    const float desiredDelay = static_cast<float>(rate * echoTime.load() / 1000.0);
    juce::Reverb::Parameters parameters;
    parameters.roomSize = roomSize.load(); parameters.damping = damping.load();
    parameters.wetLevel = 1.0f / 3.0f; parameters.dryLevel = 0; parameters.width = 1; parameters.freezeMode = 0;
    for (auto& room : rooms) room.setParameters(parameters);

    for (int offset = 0; offset < count;)
    {
        // Restablecer borra las colas despues del fundido a bypass, evitando
        // cortar una repeticion o una reverberacion a mitad de una muestra.
        if (resetPending.load() && !lowAmount.isSmoothing() && !highAmount.isSmoothing()
            && !echoAmount.isSmoothing() && !roomAmount.isSmoothing()
            && lowAmount.getCurrentValue() == 0 && highAmount.getCurrentValue() == 0
            && echoAmount.getCurrentValue() == 0 && roomAmount.getCurrentValue() == 0) {
            clearHistory(); resetPending.store(false);
        }
        const int n = juce::jmin(roomBuffer.getNumSamples(),count-offset);
        auto* left = buffer.getWritePointer(0,start+offset);
        auto* right = buffer.getWritePointer(1,start+offset);
        for (int i = 0; i < n; ++i)
        {
            const float hz = frequency.getNextValue();
            if (--coefficientCountdown <= 0) {
                if (hz != lastCutoff) {
                    const auto lp = juce::IIRCoefficients::makeLowPass(rate,hz);
                    const auto hp = juce::IIRCoefficients::makeHighPass(rate,hz);
                    for (auto& f : lowFilters) f.setCoefficients(lp);
                    for (auto& f : highFilters) f.setCoefficients(hp);
                    lastCutoff = hz;
                }
                coefficientCountdown = 16;
            }
            if (delayFade == 0 && std::abs(desiredDelay-currentDelay) > 0.01f) {
                nextDelay = desiredDelay; delayFade = delayFadeLength;
            }
            const float blend = delayFade > 0 ? 1.0f-static_cast<float>(delayFade)/delayFadeLength : 0;
            const float lo = lowAmount.getNextValue(), hi = highAmount.getNextValue();
            const float wet = echoAmount.getNextValue(), fb = feedbackGain.getNextValue();
            for (int c = 0; c < 2; ++c)
            {
                auto* data = c == 0 ? left : right;
                const float dry = data[i];
                const float low = lowFilters[static_cast<size_t>(c)].processSingleSampleRaw(dry);
                const float high = highFilters[static_cast<size_t>(c)].processSingleSampleRaw(dry);
                const float filtered = dry + lo*(low-dry) + hi*(high-dry);
                const float old = tap(c,currentDelay);
                const float delayed = delayFade > 0 ? old + blend*(tap(c,nextDelay)-old) : old;
                auto& memory = feedbackMemory[static_cast<size_t>(c)];
                memory += echoDamping*(delayed-memory);
                // El limite actua solamente dentro del bucle de realimentacion.
                delayLine[static_cast<size_t>(c)][static_cast<size_t>(writeIndex)] = juce::jlimit(-8.0f,8.0f,(echoEnabled ? filtered : 0.0f)+fb*memory);
                data[i] = filtered + wet*(delayed-filtered);
                roomBuffer.setSample(c,i,reverbEnabled ? data[i] : 0.0f);
            }
            if (delayFade > 0 && --delayFade == 0) currentDelay = nextDelay;
            if (++writeIndex == static_cast<int>(delayLine[0].size())) writeIndex = 0;
        }
        for (int c = 0; c < 2; ++c) rooms[static_cast<size_t>(c)].processMono(roomBuffer.getWritePointer(c),n);
        for (int i = 0; i < n; ++i) {
            const float amount = roomAmount.getNextValue();
            left[i] += amount*(roomBuffer.getSample(0,i)-left[i]);
            right[i] += amount*(roomBuffer.getSample(1,i)-right[i]);
        }
        offset += n;
    }
}

void EffectsProcessor::resetSettings()
{
    setFilterMode(off); setCutoff(1000); setEchoEnabled(false); setEchoTime(350);
    setFeedback(0.35f); setEchoMix(0.25f); setReverbEnabled(false);
    setRoomSize(0.45f); setDamping(0.5f); setReverbMix(0.2f); resetPending.store(true);
}
juce::var EffectsProcessor::state() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty("filter",getFilterMode()); o->setProperty("cutoff",getCutoff());
    o->setProperty("echoEnabled",isEchoEnabled()); o->setProperty("echoTime",getEchoTime());
    o->setProperty("feedback",getFeedback()); o->setProperty("echoMix",getEchoMix());
    o->setProperty("reverbEnabled",isReverbEnabled()); o->setProperty("roomSize",getRoomSize());
    o->setProperty("damping",getDamping()); o->setProperty("reverbMix",getReverbMix());
    return juce::var(o);
}
void EffectsProcessor::restore(const juce::var& value)
{
    if (const auto* o = value.getDynamicObject()) {
        const auto number = [o](const char* name,float fallback) { return o->hasProperty(name) ? static_cast<float>(static_cast<double>(o->getProperty(name))) : fallback; };
        const float mode = number("filter",0);
        setFilterMode(std::isfinite(mode) ? static_cast<int>(juce::jlimit(0.0f,2.0f,mode)) : 0);
        setCutoff(number("cutoff",1000)); setEchoEnabled(static_cast<bool>(o->getProperty("echoEnabled")));
        setEchoTime(number("echoTime",350)); setFeedback(number("feedback",0.35f)); setEchoMix(number("echoMix",0.25f));
        setReverbEnabled(static_cast<bool>(o->getProperty("reverbEnabled")));
        setRoomSize(number("roomSize",0.45f)); setDamping(number("damping",0.5f)); setReverbMix(number("reverbMix",0.2f));
    }
}

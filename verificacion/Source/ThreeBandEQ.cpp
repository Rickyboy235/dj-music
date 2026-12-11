#include "ThreeBandEQ.h"
#include <cmath>

void ThreeBandEQ::setGain(Band band, float decibels)
{
    const int index = static_cast<int>(band);
    if (index < 0 || index >= 3 || !std::isfinite(decibels)) return;
    requestedDb[static_cast<size_t>(index)].store(juce::jlimit(-12.0f, 12.0f, decibels));
}

void ThreeBandEQ::prepare(double sampleRate)
{
    rate = sampleRate;
    untilUpdate = 0;
    for (size_t band = 0; band < 3; ++band)
    {
        smoothDb[band].reset(rate, 0.02);
        smoothDb[band].setCurrentAndTargetValue(requestedDb[band].load());
        lastDb[band] = std::numeric_limits<float>::infinity();
        for (auto& channel : filters) channel[band].reset();
    }
    updateCoefficients();
}

void ThreeBandEQ::updateCoefficients()
{
    for (size_t band = 0; band < 3; ++band)
    {
        const float db = smoothDb[band].getCurrentValue();
        if (db == lastDb[band]) continue;
        lastDb[band] = db;
        const float gain = juce::Decibels::decibelsToGain(db);
        const double frequency = juce::jmin(rate * 0.4, band == bass ? 250.0 : band == mid ? 1000.0 : 4000.0);
        const auto coefficients = band == bass
            ? juce::IIRCoefficients::makeLowShelf(rate, frequency, 0.7071, gain)
            : band == mid
                ? juce::IIRCoefficients::makePeakFilter(rate, frequency, 0.8, gain)
                : juce::IIRCoefficients::makeHighShelf(rate, frequency, 0.7071, gain);
        for (auto& channel : filters) channel[band].setCoefficients(coefficients);
    }
}

void ThreeBandEQ::process(juce::AudioBuffer<float>& buffer, int count)
{
    for (size_t band = 0; band < 3; ++band)
        smoothDb[band].setTargetValue(requestedDb[band].load());

    for (int offset = 0; offset < count;)
    {
        if (untilUpdate == 0)
        {
            updateCoefficients();
            untilUpdate = 32;
        }
        const int size = juce::jmin(untilUpdate, count - offset);
        for (int channel = 0; channel < juce::jmin(2, buffer.getNumChannels()); ++channel)
        {
            auto* samples = buffer.getWritePointer(channel, offset);
            for (int sample = 0; sample < size; ++sample)
            {
                float value = samples[sample];
                for (auto& filter : filters[static_cast<size_t>(channel)])
                    value = filter.processSingleSampleRaw(value);
                samples[sample] = value;
            }
        }
        for (auto& smoother : smoothDb) smoother.skip(size);
        offset += size;
        untilUpdate -= size;
    }
}

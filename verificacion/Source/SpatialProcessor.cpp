#include "SpatialProcessor.h"
#include "../Resources/KemarData.h"
#include <cmath>

namespace { constexpr double pi = juce::MathConstants<double>::pi;
float safe(float v, float lo, float hi, float fallback) { return std::isfinite(v) ? juce::jlimit(lo, hi, v) : fallback; }
}
void SpatialProcessor::setMix(float v) { mix.store(safe(v, 0, 1, 0.8f)); }
void SpatialProcessor::setPeriod(float v) { period.store(safe(v, 4, 60, 12)); }
void SpatialProcessor::setAngle(float v) { angle.store(safe(v, -180, 180, 0)); }
void SpatialProcessor::setWidth(float v) { width.store(safe(v, 20, 120, 60)); }

void SpatialProcessor::prepare(double sampleRate)
{
    rate = std::isfinite(sampleRate) && sampleRate >= 8000 && sampleRate <= 192000 ? sampleRate : 44100;
    taps = static_cast<int>(std::ceil(128.0 * rate / 44100.0));
    table.assign(static_cast<size_t>(72 * 2 * taps), 0);
    // Remuestreo sinc con ventana: conserva los retardos entre oidos y reduce
    // aliasing si el dispositivo usa una frecuencia inferior a 44.1 kHz.
    const double ratio = 44100.0 / rate, cutoff = juce::jmin(1.0, 1.0 / ratio);
    for (int a = 0; a < 72; ++a)
        for (int ear = 0; ear < 2; ++ear)
            for (int t = 0; t < taps; ++t)
            {
                double sum = 0;
                const double source = t * ratio;
                const int base = static_cast<int>(std::floor(source));
                for (int k = base - 24; k <= base + 24; ++k)
                {
                    const double d = source - k;
                    if (k < 0 || k >= 128 || std::abs(d) >= 24) continue;
                    const double x = pi * d * cutoff;
                    const double sinc = std::abs(x) < 1e-9 ? 1 : std::sin(x) / x;
                    sum += Kemar::horizontal[a][ear][k] / 32768.0 * cutoff * sinc * (0.5 + 0.5 * std::cos(pi * d / 24));
                }
                table[static_cast<size_t>((a * 2 + ear) * taps + t)] = static_cast<float>(sum * ratio);
            }
    for (auto& h : history) h.assign(static_cast<size_t>(2 * taps), 0);
    for (auto& f : filters) f.assign(static_cast<size_t>(taps), 0);
    wet.reset(rate, 0.06); wet.setCurrentAndTargetValue(0);
    rotationSpeed.reset(rate, 0.15); rotationSpeed.setCurrentAndTargetValue(0);
    centre.reset(rate, 0.15); centre.setCurrentAndTargetValue(angle.load());
    spread.reset(rate, 0.15); spread.setCurrentAndTargetValue(width.load());
    phase = 0; cursor = 0; control = 0;
    phaseDecay = std::exp(-1.0 / (rate * 0.10));
    lastAngle = angle.load();
    updateFilters();
}

void SpatialProcessor::updateFilters()
{
    const float direction = static_cast<float>(phase) + centre.getCurrentValue();
    displayAngle.store(std::remainder(direction, 360.0f));
    for (int source = 0; source < 2; ++source)
    {
        float degrees = std::fmod(direction + (source == 0 ? -0.5f : 0.5f) * spread.getCurrentValue(), 360.0f);
        if (degrees < 0) degrees += 360;
        const float index = degrees / 5;
        const int a = static_cast<int>(index) % 72, b = (a + 1) % 72;
        const float blend = index - std::floor(index);
        for (int ear = 0; ear < 2; ++ear)
        {
            auto& f = filters[static_cast<size_t>(source * 2 + ear)];
            const float* first = table.data() + (a * 2 + ear) * taps;
            const float* second = table.data() + (b * 2 + ear) * taps;
            for (int t = 0; t < taps; ++t) f[static_cast<size_t>(t)] = (first[t] + blend * (second[t] - first[t])) * 0.5f;
        }
    }
}

void SpatialProcessor::process(juce::AudioBuffer<float>& buffer, int start, int count)
{
    if (taps == 0 || buffer.getNumChannels() < 2 || count <= 0) return;
    juce::ScopedNoDenormals noDenormals;
    wet.setTargetValue(enabled.load() ? mix.load() : 0);
    const bool rotating = orbit.load();
    rotationSpeed.setTargetValue(rotating ? (reverse.load() ? -360.0f : 360.0f) / period.load() : 0);
    const float requested = angle.load();
    if (requested != lastAngle) {
        // La posicion cruza -180/180 por el recorrido mas corto.
        centre.setTargetValue(centre.getCurrentValue() + std::remainder(requested - centre.getCurrentValue(), 360.0f));
        lastAngle = requested;
    }
    spread.setTargetValue(width.load());
    auto* left = buffer.getWritePointer(0, start);
    auto* right = buffer.getWritePointer(1, start);
    for (int i = 0; i < count; ++i)
    {
        const float amount = juce::jlimit(0.0f, 1.0f, wet.getNextValue());
        phase = std::remainder(phase + rotationSpeed.getNextValue() / rate, 360.0);
        if (!rotating) phase *= phaseDecay; // La posicion fija corresponde al angulo del control.
        centre.getNextValue(); spread.getNextValue();
        if (++control >= 16) {
            if (amount > 0) updateFilters();
            else displayAngle.store(std::remainder(static_cast<float>(phase) + centre.getCurrentValue(), 360.0f));
            control = 0;
        }
        if (--cursor < 0) cursor = taps - 1;
        history[0][static_cast<size_t>(cursor)] = history[0][static_cast<size_t>(cursor + taps)] = left[i];
        history[1][static_cast<size_t>(cursor)] = history[1][static_cast<size_t>(cursor + taps)] = right[i];
        if (amount <= 0) continue; // Bypass exacto, historial siempre actualizado.
        float binaural[2] {};
        for (int ear = 0; ear < 2; ++ear)
            for (int source = 0; source < 2; ++source)
            {
                const auto* h = history[static_cast<size_t>(source)].data() + cursor;
                const auto* f = filters[static_cast<size_t>(source * 2 + ear)].data();
                float sum = 0;
                for (int t = 0; t < taps; ++t) sum += h[t] * f[t];
                binaural[ear] += sum;
            }
        left[i] += amount * (binaural[0] - left[i]);
        right[i] += amount * (binaural[1] - right[i]);
    }
}

juce::var SpatialProcessor::state() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty("enabled", isEnabled()); o->setProperty("mix", getMix());
    o->setProperty("period", getPeriod()); o->setProperty("angle", getAngle());
    o->setProperty("width", getWidth()); o->setProperty("orbit", getOrbit()); o->setProperty("reverse", getReverse());
    return juce::var(o);
}
void SpatialProcessor::restore(const juce::var& v)
{
    if (const auto* o = v.getDynamicObject())
    {
        const auto number = [o](const char* key, float fallback) { return o->hasProperty(key) ? static_cast<float>(static_cast<double>(o->getProperty(key))) : fallback; };
        setEnabled(static_cast<bool>(o->getProperty("enabled")));
        setMix(number("mix", 0.8f)); setPeriod(number("period", 12));
        setAngle(number("angle", 0)); setWidth(number("width", 60));
        setOrbit(!o->hasProperty("orbit") || static_cast<bool>(o->getProperty("orbit")));
        setReverse(static_cast<bool>(o->getProperty("reverse")));
    }
}

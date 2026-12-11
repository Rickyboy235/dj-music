#include "MusicAnalysis.h"
#include <algorithm>
#include <cmath>
#include <vector>

bool TrackAnalysis::matches(const juce::File& file) const
{
    return valid && file.existsAsFile() && bytes == file.getSize()
        && modified == file.getLastModificationTime().toMilliseconds();
}

TrackAnalysis MusicAnalysis::analyse(const juce::File& file,
                                    const std::function<bool()>& cancelled)
{
    TrackAnalysis result;
    if (cancelled()) { result.error = "Cancelado"; return result; }
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (!reader || reader->sampleRate <= 0 || reader->lengthInSamples <= 0)
    { result.error = "Archivo no disponible o formato no valido"; return result; }
    result.bytes = file.getSize();
    result.modified = file.getLastModificationTime().toMilliseconds();
    result.duration = reader->lengthInSamples / reader->sampleRate;
    // Hasta 90 segundos, omitiendo como máximo los primeros cinco segundos.
    const auto start = static_cast<juce::int64>(juce::jmin(5.0, result.duration * 0.05) * reader->sampleRate);
    const auto end = juce::jmin(reader->lengthInSamples,
        start + static_cast<juce::int64>(90.0 * reader->sampleRate));
    const int hop = juce::jmax(1, static_cast<int>(std::round(reader->sampleRate / 200.0)));
    const double envelopeRate = reader->sampleRate / hop;
    juce::AudioBuffer<float> buffer(2, 4096);
    std::vector<double> envelope;
    envelope.reserve(static_cast<size_t>((end - start) / hop + 1));
    double total = 0.0, hopEnergy = 0.0;
    juce::int64 sampleCount = 0;
    int inHop = 0;
    for (auto position = start; position < end;)
    {
        if (cancelled()) { result.error = "Cancelado"; return result; }
        const int count = static_cast<int>(juce::jmin<juce::int64>(4096, end - position));
        if (!reader->read(&buffer, 0, count, position, true, true))
        { result.error = "Error al leer audio"; return result; }
        for (int i = 0; i < count; ++i)
        {
            const double left = buffer.getSample(0, i), right = buffer.getSample(1, i);
            const double energy = (left * left + right * right) * 0.5;
            total += energy;
            hopEnergy += energy;
            ++sampleCount;
            if (++inHop == hop)
            {
                envelope.push_back(std::sqrt(hopEnergy / hop));
                inHop = 0;
                hopEnergy = 0.0;
            }
        }
        position += count;
    }
    result.rmsDb = juce::Decibels::gainToDecibels(std::sqrt(total / juce::jmax<juce::int64>(1, sampleCount)), -100.0);
    result.valid = true;
    result.gridAnalysed = true;
    if (envelope.size() < static_cast<size_t>(envelopeRate * 6) || result.rmsDb < -70.0)
        return result;
    // Los aumentos de energía aproximan los ataques de golpes de percusión.
    std::vector<double> onset(envelope.size(), 0.0);
    double onsetEnergy = 0.0;
    for (size_t i = 1; i < envelope.size(); ++i)
    {
        onset[i] = juce::jmax(0.0, envelope[i] - envelope[i - 1]);
        onsetEnergy += onset[i] * onset[i];
    }
    if (onsetEnergy < 1.0e-10) return result;
    const int firstLag = static_cast<int>(std::ceil(envelopeRate * 60.0 / 180.0));
    const int lastLag = static_cast<int>(std::floor(envelopeRate * 60.0 / 70.0));
    double best = 0.0;
    int bestLag = 0;
    for (int lag = firstLag; lag <= lastLag; ++lag)
    {
        if (cancelled()) { result.valid = false; result.error = "Cancelado"; return result; }
        double dot = 0.0, firstEnergy = 0.0, secondEnergy = 0.0;
        for (size_t i = static_cast<size_t>(lag); i < onset.size(); ++i)
        {
            dot += onset[i] * onset[i - static_cast<size_t>(lag)];
            firstEnergy += onset[i] * onset[i];
            secondEnergy += onset[i - static_cast<size_t>(lag)] * onset[i - static_cast<size_t>(lag)];
        }
        const double correlation = dot / std::sqrt(juce::jmax(1.0e-20, firstEnergy * secondEnergy));
        // En empates favorecemos el primer periodo, evitando duplicar su duración.
        if (correlation > best + 0.005) { best = correlation; bestLag = lag; }
    }
    result.confidence = best;
    if (best > 0.18 && bestLag > 0) {
        result.bpm = envelopeRate * 60.0 / bestLag;
        // Plegar ataques en un periodo y ajustar una recta a los golpes coherentes
        // mejora el tempo frente a la cuantizacion de la autocorrelacion por hops.
        const double period = 60.0/result.bpm;
        const double maximum = *std::max_element(onset.begin(),onset.end());
        std::vector<std::pair<double,double>> peaks;
        std::vector<double> histogram(static_cast<size_t>(bestLag),0);
        double totalWeight = 0;
        for (size_t i = 1; i+1 < onset.size(); ++i) {
            if (onset[i] < maximum*0.2 || onset[i] < onset[i-1] || onset[i] <= onset[i+1]) continue;
            const double time = start/reader->sampleRate+i/envelopeRate;
            peaks.emplace_back(time,onset[i]); totalWeight += onset[i];
            const int bin = juce::jlimit(0,bestLag-1,static_cast<int>(std::fmod(time,period)/period*bestLag));
            histogram[static_cast<size_t>(bin)] += onset[i];
        }
        int bestBin = 0; double phaseScore = -1;
        for (int bin = 0; bin < bestLag; ++bin) {
            double score = 0;
            for (int d = -2; d <= 2; ++d) score += histogram[static_cast<size_t>((bin+d+bestLag)%bestLag)]*(3-std::abs(d));
            if (score > phaseScore) { phaseScore = score; bestBin = bin; }
        }
        const double phase = (bestBin+0.5)/envelopeRate;
        const double tolerance = juce::jlimit(0.025,0.06,period*0.12);
        double w=0,k=0,t=0,kk=0,kt=0; int hits=0;
        for (const auto& peak : peaks) {
            const double index = std::round((peak.first-phase)/period);
            if (std::abs(peak.first-phase-index*period) > tolerance) continue;
            w += peak.second; k += peak.second*index; t += peak.second*peak.first;
            kk += peak.second*index*index; kt += peak.second*index*peak.first; ++hits;
        }
        const double determinant = w*kk-k*k;
        if (hits >= 6 && determinant > 1e-12) {
            const double fitted = (w*kt-k*t)/determinant;
            const double offset = (t-fitted*k)/w;
            if (fitted > period*0.96 && fitted < period*1.04) {
                double residual = 0;
                for (const auto& peak : peaks) {
                    const double index = std::round((peak.first-phase)/period);
                    if (std::abs(peak.first-phase-index*period) <= tolerance)
                        residual += peak.second*std::pow(peak.first-offset-index*fitted,2);
                }
                result.bpm = 60.0/fitted;
                result.beatOffset = std::fmod(offset,fitted);
                if (result.beatOffset < 0) result.beatOffset += fitted;
                if (fitted-result.beatOffset < 0.006) result.beatOffset = 0;
                result.beatConfidence = w/juce::jmax(1e-12,totalWeight)*juce::jlimit(0.0,1.0,1-std::sqrt(residual/w)/tolerance);
                result.gridValid = result.beatConfidence >= 0.35 && best >= 0.3;
            }
        }
    }
    return result;
}

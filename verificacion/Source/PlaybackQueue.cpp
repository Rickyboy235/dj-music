#include "PlaybackQueue.h"
#include <algorithm>
#include <cmath>
#include <set>

void PlaybackQueue::reset(const juce::StringArray& paths)
{
    remaining.clear();
    for (const auto& path : paths)
        if (std::find(remaining.begin(), remaining.end(), path) == remaining.end()) remaining.push_back(path);
    shuffled = remaining;
    std::shuffle(shuffled.begin(), shuffled.end(), rng);
}
void PlaybackQueue::markSelected(const juce::String& path)
{
    for (auto* list : { &remaining, &shuffled })
        list->erase(std::remove(list->begin(), list->end(), path), list->end());
}

std::vector<Recommendation> PlaybackQueue::recommend(const juce::StringArray& paths,
    const juce::String& reference, const AnalysisMap& analyses)
{
    std::vector<Recommendation> recommendations;
    const auto current = analyses.find(reference);
    if (current == analyses.end() || !current->second.valid || current->second.rmsDb < -70.0)
        return recommendations;
    std::set<juce::String> considered;
    for (const auto& path : paths)
    {
        if (!considered.insert(path).second) continue;
        const auto candidate = analyses.find(path);
        if (path == reference || candidate == analyses.end() || !candidate->second.valid
            || candidate->second.rmsDb < -70.0) continue;
        const auto& a = current->second;
        const auto& b = candidate->second;
        const double volumeDifference = std::abs(a.rmsDb - b.rmsDb);
        const bool tempoKnown = a.bpm > 0 && b.bpm > 0;
        const double tempoDifference = tempoKnown ? std::abs(a.bpm - b.bpm) : 0.0;
        Recommendation item;
        item.path = path;
        item.score = volumeDifference * 0.6 + (tempoKnown ? tempoDifference : 20.0);
        item.reason = tempoKnown
            ? juce::String(b.bpm, 1) + " BPM aprox. | diferencia " + juce::String(tempoDifference, 1) + " BPM"
            : "Ritmo no estimado";
        item.reason += " | nivel " + juce::String(b.rmsDb, 1) + " dB RMS";
        recommendations.push_back(item);
    }
    std::stable_sort(recommendations.begin(), recommendations.end(),
        [](const auto& a, const auto& b) { return a.score < b.score; });
    return recommendations;
}

std::vector<juce::String> PlaybackQueue::preview(Mode mode, const juce::String& reference,
                                              const AnalysisMap& analyses) const
{
    if (mode == manual) return remaining;
    if (mode == random) return shuffled;
    juce::StringArray paths;
    for (const auto& path : remaining) paths.add(path);
    const auto ranked = recommend(paths, reference, analyses);
    std::vector<juce::String> result;
    for (const auto& item : ranked) result.push_back(item.path);
    // Los archivos sin datos quedan al final; sin análisis se usa orden aleatorio.
    for (const auto& path : shuffled)
        if (std::find(result.begin(), result.end(), path) == result.end()) result.push_back(path);
    return result;
}

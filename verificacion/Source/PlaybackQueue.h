#pragma once
#include "MusicAnalysis.h"
#include <random>
#include <vector>

struct Recommendation
{
    juce::String path, reason;
    double score = 0.0;
};

class PlaybackQueue
{
public:
    enum Mode { manual = 1, random = 2, intelligent = 3 };
    explicit PlaybackQueue(unsigned int seed = std::random_device{}()) : rng(seed) {}
    void reset(const juce::StringArray& paths);
    void markSelected(const juce::String& path);
    std::vector<juce::String> preview(Mode mode, const juce::String& reference,
                                    const AnalysisMap& analyses) const;
    static std::vector<Recommendation> recommend(const juce::StringArray& paths,
        const juce::String& reference, const AnalysisMap& analyses);
    int remainingCount() const { return static_cast<int>(remaining.size()); }
private:
    std::vector<juce::String> remaining, shuffled;
    std::mt19937 rng;
};

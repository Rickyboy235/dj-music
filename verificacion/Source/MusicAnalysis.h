#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <functional>
#include <map>

struct TrackAnalysis
{
    bool valid = false;
    double bpm = 0.0, confidence = 0.0, rmsDb = -100.0, duration = 0.0;
    double beatOffset = 0.0, beatConfidence = 0.0;
    bool gridAnalysed = false, gridValid = false, gridManual = false;
    juce::int64 bytes = 0, modified = 0;
    juce::String error;
    bool matches(const juce::File& file) const;
};
using AnalysisMap = std::map<juce::String, TrackAnalysis>;

// Análisis local y aproximado: no descarga música ni usa servicios externos.
class MusicAnalysis
{
public:
    static TrackAnalysis analyse(const juce::File& file,
        const std::function<bool()>& cancelled = [] { return false; });
};

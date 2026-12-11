#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <functional>
#include <vector>

struct SongMetadata
{
    juce::String title, artist, genre;
};
struct DiscoveredSong
{
    juce::String title, artist, recordingId, reason;
};
struct DiscoveryResult
{
    std::vector<DiscoveredSong> songs;
    juce::String error, notice;
};
class MusicDiscovery
{
public:
    static SongMetadata readMetadata(const juce::File& file);
    static juce::String normalize(const juce::String& text);
    static juce::String baseTitle(const juce::String& text);
    static bool validId(const juce::String& id);
    static juce::String quoted(const juce::String& text);
    static std::vector<DiscoveredSong> parseRecordings(const juce::var& json,
        const std::vector<SongMetadata>& known, const juce::String& reason);
    static DiscoveryResult search(const juce::String& artist, const juce::String& genre, bool otherArtists,
        const std::vector<SongMetadata>& known, const std::function<bool()>& cancelled = [] { return false; });
};

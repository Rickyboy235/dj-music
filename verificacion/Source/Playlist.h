#pragma once
#include <juce_core/juce_core.h>
#include <vector>

struct Playlist
{
    juce::String name;
    juce::StringArray tracks;
};

// Operaciones sobre las listas: nunca eliminan archivos del disco.
namespace PlaylistEdits
{
inline bool contains(const std::vector<Playlist>& lists, int index)
{
    return index >= 0 && index < static_cast<int>(lists.size());
}
inline juce::Result validateName(const std::vector<Playlist>& lists, const juce::String& value, int except = -1)
{
    const auto name = value.trim();
    if (name.isEmpty()) return juce::Result::fail("Escribe un nombre para la lista.");
    for (int i = 0; i < static_cast<int>(lists.size()); ++i)
        if (i != except && lists[static_cast<size_t>(i)].name.equalsIgnoreCase(name))
            return juce::Result::fail("Ya existe una lista con ese nombre.");
    return juce::Result::ok();
}
inline juce::Result rename(std::vector<Playlist>& lists, int index, const juce::String& name)
{
    if (!contains(lists, index)) return juce::Result::fail("Selecciona una lista.");
    const auto result = validateName(lists, name, index);
    if (result.wasOk()) lists[static_cast<size_t>(index)].name = name.trim();
    return result;
}
inline bool erase(std::vector<Playlist>& lists, int index)
{
    if (!contains(lists, index)) return false;
    lists.erase(lists.begin() + index);
    return true;
}
inline int removeTracks(std::vector<Playlist>& lists, int index, const juce::StringArray& selected)
{
    if (!contains(lists, index)) return 0;
    auto& tracks = lists[static_cast<size_t>(index)].tracks;
    const int before = tracks.size();
    for (const auto& path : selected) tracks.removeString(path);
    return before - tracks.size();
}
}

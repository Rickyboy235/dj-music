#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "MusicDiscovery.h"

class DiscoveryPanel final : public juce::Component, private juce::ListBoxModel
{
public:
    DiscoveryPanel();
    ~DiscoveryPanel() override { list.setModel(nullptr); }
    std::function<void(const juce::String&, const juce::String&, bool)> onSearch;
    std::function<void()> onUseSong;
    void useMetadata(const SongMetadata& song);
    void showResult(const DiscoveryResult& result);
    void setBusy(bool busy);
    void resized() override;
private:
    int getNumRows() override { return static_cast<int>(items.size()); }
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override;
    juce::Label heading, note, artistLabel, genreLabel, status;
    juce::TextEditor artist, genre;
    juce::ComboBox kind;
    juce::TextButton useSong { "Usar cancion" }, search { "Buscar en internet" }, open { "Ver ficha del titulo" };
    juce::ListBox list;
    std::vector<DiscoveredSong> items;
};

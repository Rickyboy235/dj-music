#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PlaybackQueue.h"

class RecommendationPanel final : public juce::Component, private juce::ListBoxModel
{
public:
    RecommendationPanel();
    ~RecommendationPanel() override { list.setModel(nullptr); }
    void update(const std::vector<Recommendation>& entries, const juce::String& reference,
                const juce::String& queueText, const juce::String& progress);
    std::function<void(const juce::String&, bool)> onLoad;
    void resized() override;
    void setPersonalMode(bool value)
    {
        loadA.setButtonText(value ? "Reproducir despues" : "Cargar en A");
        loadB.setButtonText(value ? "Al final" : "Cargar en B");
    }
private:
    int getNumRows() override { return juce::jmax(1, static_cast<int>(items.size())); }
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override;
    void loadSelected(bool intoA);
    std::vector<Recommendation> items;
    juce::Label heading, referenceLabel, queueLabel, analysisLabel;
    juce::ListBox list;
    juce::TextButton loadA { "Cargar en A" }, loadB { "Cargar en B" };
};

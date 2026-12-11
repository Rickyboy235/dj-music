#pragma once
#include "Deck.h"
#include "ThreeBandEQ.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

class DeckPanel final : public juce::Component
{
public:
    DeckPanel(Deck& source, const juce::String& name);
    void showLoadedTrack(const juce::String& filename);
    void paint(juce::Graphics&) override;
    void resized() override;
    std::function<void()> onLoad;
    std::function<void(float)> onVolumeChange;
    std::function<void(ThreeBandEQ::Band, float)> onEqChange;
    std::function<void()> onPlay, onPauseOrStop;

private:
    Deck& deck;
    juce::Label title, trackName;
    juce::TextButton loadButton { "Cargar seleccion" };
    juce::TextButton playButton { "Reproducir" };
    juce::TextButton pauseButton { "Pausar" };
    juce::TextButton stopButton { "Detener" };
    juce::Slider volume;
    std::array<juce::Slider, 3> eqControls;
    std::array<juce::Label, 3> eqLabels;
    juce::TextButton resetEq { "Restablecer EQ" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeckPanel)
};

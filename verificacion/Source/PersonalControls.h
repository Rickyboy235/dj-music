#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PersonalPlayer.h"

class PersonalControls final : public juce::Component
{
public:
    explicit PersonalControls(PersonalPlayer& player);
    void refresh();
    void resized() override;
private:
    PersonalPlayer& player;
    juce::Label song, progress, fadeLabel;
    juce::TextButton play { "Reproducir" }, pause { "Pausar" }, stop { "Detener" }, next { "Siguiente" };
    juce::TextButton reset { "Restablecer EQ" };
    juce::ToggleButton repeat { "Repetir lista" };
    juce::Slider fade;
    std::array<juce::Slider, 3> eq;
    std::array<juce::Label, 3> eqLabels;
};

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "SpatialProcessor.h"

class SpatialPanel final : public juce::Component
{
public:
    SpatialPanel();
    void bind(SpatialProcessor& value);
    void refresh();
    void resized() override;
    std::function<void()> onChange;
private:
    SpatialProcessor* processor = nullptr;
    juce::ToggleButton enabled { "Activar experiencia 8D" }, orbit { "Giro automatico" }, reverse { "Invertir giro" };
    juce::Slider intensity, period, angle, width;
    juce::Label intro, intensityLabel, periodLabel, angleLabel, widthLabel, position, credits;
    juce::TextButton reset { "Restablecer efecto" };
};

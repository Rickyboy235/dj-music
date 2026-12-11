#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "EffectsProcessor.h"

class EffectsPanel final : public juce::Component
{
public:
    EffectsPanel();
    void bind(EffectsProcessor&);
    void resized() override;
    std::function<void()> onChange;
private:
    void changed();
    EffectsProcessor* processor = nullptr;
    juce::ComboBox filterMode;
    juce::ToggleButton echoEnabled { "Activar eco" }, reverbEnabled { "Activar reverberacion" };
    juce::Slider cutoff, echoTime, feedback, echoMix, roomSize, damping, reverbMix;
    juce::Label filterTitle, cutoffLabel, echoTimeLabel, feedbackLabel, echoMixLabel, roomSizeLabel, dampingLabel, reverbMixLabel, note;
    juce::TextButton reset { "Restablecer efectos" };
};

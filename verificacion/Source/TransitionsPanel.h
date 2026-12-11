#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "DJTransitions.h"

class TransitionsPanel final : public juce::Component
{
public:
    TransitionsPanel();
    void resized() override;
    void updateDeck(bool intoA,const juce::String& path,const TrackAnalysis* analysis,const Deck& deck);
    void setStatus(const juce::String& text) { stateLabel.setText(text,juce::dontSendNotification); }
    double seconds() const { return duration.getValue(); }
    int beatCount() const { return units.getSelectedId()==1 ? 0 : units.getSelectedId(); }
    bool align() const { return alignEntry.getToggleState(); }
    CrossfadeRamp::Curve curve() const { return shape.getSelectedId()==2 ? CrossfadeRamp::equalPower : CrossfadeRamp::linear; }
    juce::var settings() const;
    void restore(const juce::var&);
    std::function<void()> onAnalyse,onCancel,onNormal,onSettings;
    std::function<void(bool,bool)> onAction;
    std::function<void(bool,double,double,bool)> onGrid;
private:
    juce::TextButton analyse { "Analizar A y B" }, syncB { "Sync B con A" }, syncA { "Sync A con B" },
        normal { "Velocidad normal (en pausa)" }, fadeB { "Mezclar A -> B" }, fadeA { "Mezclar B -> A" }, cancel { "Cancelar transicion" };
    juce::Label heading, fadeHeading, durationLabel, stateLabel, note;
    std::array<juce::Label,2> deckInfo,bpmLabels,offsetLabels;
    std::array<juce::TextEditor,2> bpm,offset;
    std::array<juce::TextButton,2> apply,mark;
    juce::Slider duration;
    juce::ComboBox units,shape;
    juce::ToggleButton alignEntry { "Alinear entrada al siguiente pulso" };
    std::array<juce::String,2> lastPath;
    std::array<double,2> lastBpm {-1,-1},lastOffset {-1,-1};
};

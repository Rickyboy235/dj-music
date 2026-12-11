#include "EffectsPanel.h"

EffectsPanel::EffectsPanel()
{
    for (auto* c : std::initializer_list<juce::Component*>{ &filterMode, &echoEnabled, &reverbEnabled, &cutoff, &echoTime,
        &feedback, &echoMix, &roomSize, &damping, &reverbMix, &filterTitle, &cutoffLabel, &echoTimeLabel, &feedbackLabel,
        &echoMixLabel, &roomSizeLabel, &dampingLabel, &reverbMixLabel, &note, &reset }) addAndMakeVisible(c);
    filterTitle.setText("Filtro de transicion",juce::dontSendNotification);
    filterMode.addItem("Filtro desactivado",1); filterMode.addItem("Pasa bajos: sonido mas oscuro",2); filterMode.addItem("Pasa altos: quitar graves",3);
    const std::pair<juce::Label*,juce::String> labels[] = {
        { &cutoffLabel,"Frecuencia del filtro" }, { &echoTimeLabel,"Tiempo entre repeticiones" },
        { &feedbackLabel,"Realimentacion / repeticiones" }, { &echoMixLabel,"Mezcla de eco" },
        { &roomSizeLabel,"Tamano de la sala" }, { &dampingLabel,"Absorcion de agudos" }, { &reverbMixLabel,"Mezcla de reverberacion" }
    };
    for (const auto& item : labels) item.first->setText(item.second,juce::dontSendNotification);
    for (auto* slider : { &cutoff,&echoTime,&feedback,&echoMix,&roomSize,&damping,&reverbMix }) {
        slider->setSliderStyle(juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle(juce::Slider::TextBoxRight,false,76,24);
    }
    cutoff.setRange(20,20000,1); cutoff.setSkewFactorFromMidPoint(1000); cutoff.setTextValueSuffix(" Hz");
    echoTime.setRange(50,1500,1); echoTime.setTextValueSuffix(" ms");
    feedback.setRange(0,80,1); feedback.setTextValueSuffix(" %");
    for (auto* slider : { &echoMix,&roomSize,&damping,&reverbMix }) { slider->setRange(0,100,1); slider->setTextValueSuffix(" %"); }
    note.setText("Los efectos se incluyen al grabar.\nEmpieza con mezclas de 15-25 %.\nDesplaza el panel para ver todos los ajustes.",juce::dontSendNotification);
    note.setFont(juce::Font(juce::FontOptions(12.0f)));
    filterMode.onChange = [this] { if (processor) { processor->setFilterMode(filterMode.getSelectedId()-1); changed(); } };
    echoEnabled.onClick = [this] { if (processor) { processor->setEchoEnabled(echoEnabled.getToggleState()); changed(); } };
    reverbEnabled.onClick = [this] { if (processor) { processor->setReverbEnabled(reverbEnabled.getToggleState()); changed(); } };
    cutoff.onValueChange = [this] { if (processor) { processor->setCutoff(static_cast<float>(cutoff.getValue())); changed(); } };
    echoTime.onValueChange = [this] { if (processor) { processor->setEchoTime(static_cast<float>(echoTime.getValue())); changed(); } };
    feedback.onValueChange = [this] { if (processor) { processor->setFeedback(static_cast<float>(feedback.getValue()/100)); changed(); } };
    echoMix.onValueChange = [this] { if (processor) { processor->setEchoMix(static_cast<float>(echoMix.getValue()/100)); changed(); } };
    roomSize.onValueChange = [this] { if (processor) { processor->setRoomSize(static_cast<float>(roomSize.getValue()/100)); changed(); } };
    damping.onValueChange = [this] { if (processor) { processor->setDamping(static_cast<float>(damping.getValue()/100)); changed(); } };
    reverbMix.onValueChange = [this] { if (processor) { processor->setReverbMix(static_cast<float>(reverbMix.getValue()/100)); changed(); } };
    reset.onClick = [this] { if (processor) { processor->resetSettings(); bind(*processor); changed(); } };
}
void EffectsPanel::changed() { if (onChange) onChange(); }
void EffectsPanel::bind(EffectsProcessor& value)
{
    processor = &value;
    filterMode.setSelectedId(value.getFilterMode()+1,juce::dontSendNotification);
    echoEnabled.setToggleState(value.isEchoEnabled(),juce::dontSendNotification);
    reverbEnabled.setToggleState(value.isReverbEnabled(),juce::dontSendNotification);
    cutoff.setValue(value.getCutoff(),juce::dontSendNotification); echoTime.setValue(value.getEchoTime(),juce::dontSendNotification);
    feedback.setValue(value.getFeedback()*100,juce::dontSendNotification); echoMix.setValue(value.getEchoMix()*100,juce::dontSendNotification);
    roomSize.setValue(value.getRoomSize()*100,juce::dontSendNotification); damping.setValue(value.getDamping()*100,juce::dontSendNotification);
    reverbMix.setValue(value.getReverbMix()*100,juce::dontSendNotification);
}
void EffectsPanel::resized()
{
    auto area = getLocalBounds().reduced(6);
    filterTitle.setBounds(area.removeFromTop(24)); filterMode.setBounds(area.removeFromTop(30));
    const auto sliderRow = [&area](juce::Label& label, juce::Slider& slider) { label.setBounds(area.removeFromTop(22)); slider.setBounds(area.removeFromTop(30)); };
    sliderRow(cutoffLabel,cutoff);
    area.removeFromTop(8); echoEnabled.setBounds(area.removeFromTop(30));
    sliderRow(echoTimeLabel,echoTime); sliderRow(feedbackLabel,feedback); sliderRow(echoMixLabel,echoMix);
    area.removeFromTop(8); reverbEnabled.setBounds(area.removeFromTop(30));
    sliderRow(roomSizeLabel,roomSize); sliderRow(dampingLabel,damping); sliderRow(reverbMixLabel,reverbMix);
    area.removeFromTop(8); reset.setBounds(area.removeFromTop(30)); area.removeFromTop(6); note.setBounds(area.removeFromTop(55));
}

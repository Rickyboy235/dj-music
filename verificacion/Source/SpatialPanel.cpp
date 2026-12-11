#include "SpatialPanel.h"

SpatialPanel::SpatialPanel()
{
    for (auto* c : std::initializer_list<juce::Component*>{ &enabled, &orbit, &reverse, &intensity, &period, &angle, &width,
        &intro, &intensityLabel, &periodLabel, &angleLabel, &widthLabel, &position, &credits, &reset }) addAndMakeVisible(c);
    intro.setText("Audio binaural | Usa auriculares", juce::dontSendNotification);
    intensityLabel.setText("Intensidad", juce::dontSendNotification);
    periodLabel.setText("Segundos por vuelta", juce::dontSendNotification);
    angleLabel.setText("Orientacion / posicion fija", juce::dontSendNotification);
    widthLabel.setText("Apertura estereo", juce::dontSendNotification);
    credits.setText("HRTF KEMAR: Gardner y Martin\nMIT Media Lab (1994)\nPosicion horizontal, sin seguimiento de cabeza.", juce::dontSendNotification);
    credits.setFont(juce::Font(juce::FontOptions(12.0f)));
    for (auto* s : { &intensity, &period, &angle, &width }) {
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 24);
    }
    intensity.setRange(0, 100, 1); intensity.setTextValueSuffix(" %");
    period.setRange(4, 60, 0.1); period.setTextValueSuffix(" s");
    angle.setRange(-180, 180, 1); angle.setTextValueSuffix(" deg");
    width.setRange(20, 120, 1); width.setTextValueSuffix(" deg");
    enabled.onClick = [this] { if (processor) { processor->setEnabled(enabled.getToggleState()); if (onChange) onChange(); } };
    orbit.onClick = [this] { if (processor) { processor->setOrbit(orbit.getToggleState()); refresh(); if (onChange) onChange(); } };
    reverse.onClick = [this] { if (processor) { processor->setReverse(reverse.getToggleState()); if (onChange) onChange(); } };
    intensity.onValueChange = [this] { if (processor) { processor->setMix(static_cast<float>(intensity.getValue() / 100)); if (onChange) onChange(); } };
    period.onValueChange = [this] { if (processor) { processor->setPeriod(static_cast<float>(period.getValue())); if (onChange) onChange(); } };
    angle.onValueChange = [this] { if (processor) { processor->setAngle(static_cast<float>(angle.getValue())); if (onChange) onChange(); } };
    width.onValueChange = [this] { if (processor) { processor->setWidth(static_cast<float>(width.getValue())); if (onChange) onChange(); } };
    reset.onClick = [this] {
        if (!processor) return;
        processor->setEnabled(false); processor->setMix(0.8f); processor->setPeriod(12);
        processor->setAngle(0); processor->setWidth(60); processor->setOrbit(true); processor->setReverse(false);
        bind(*processor); if (onChange) onChange();
    };
}
void SpatialPanel::bind(SpatialProcessor& value)
{
    processor = &value;
    enabled.setToggleState(value.isEnabled(), juce::dontSendNotification);
    orbit.setToggleState(value.getOrbit(), juce::dontSendNotification);
    reverse.setToggleState(value.getReverse(), juce::dontSendNotification);
    intensity.setValue(value.getMix() * 100, juce::dontSendNotification);
    period.setValue(value.getPeriod(), juce::dontSendNotification);
    angle.setValue(value.getAngle(), juce::dontSendNotification);
    width.setValue(value.getWidth(), juce::dontSendNotification);
    refresh();
}
void SpatialPanel::refresh()
{
    if (!processor) return;
    position.setText("Direccion: " + juce::String(processor->currentAngle(), 1) + " deg", juce::dontSendNotification);
    period.setEnabled(processor->getOrbit()); reverse.setEnabled(processor->getOrbit());
}
void SpatialPanel::resized()
{
    auto area = getLocalBounds().reduced(6);
    intro.setBounds(area.removeFromTop(25)); enabled.setBounds(area.removeFromTop(30));
    orbit.setBounds(area.removeFromTop(28)); reverse.setBounds(area.removeFromTop(28));
    for (auto pair : { std::make_pair(&intensityLabel, &intensity), std::make_pair(&periodLabel, &period),
        std::make_pair(&angleLabel, &angle), std::make_pair(&widthLabel, &width) }) {
        pair.first->setBounds(area.removeFromTop(22)); pair.second->setBounds(area.removeFromTop(30));
    }
    position.setBounds(area.removeFromTop(26)); reset.setBounds(area.removeFromTop(28));
    area.removeFromTop(6); credits.setBounds(area.removeFromTop(60));
}

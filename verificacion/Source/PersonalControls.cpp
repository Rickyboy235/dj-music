#include "PersonalControls.h"

PersonalControls::PersonalControls(PersonalPlayer& source) : player(source)
{
    for (juce::Component* component : std::initializer_list<juce::Component*>{
        &song, &progress, &fadeLabel, &play, &pause, &stop, &next, &reset, &repeat, &fade })
        addAndMakeVisible(component);
    play.onClick = [this] { player.play(); };
    pause.onClick = [this] { player.pause(); };
    stop.onClick = [this] { player.stop(); };
    next.onClick = [this] { player.next(); };
    repeat.onClick = [this] { player.setRepeat(repeat.getToggleState()); };
    fadeLabel.setText("Entrada antes del final", juce::dontSendNotification);
    fade.setRange(0.0, 12.0, 0.5);
    fade.setTextValueSuffix(" s");
    fade.setTextBoxStyle(juce::Slider::TextBoxRight, false, 65, 24);
    fade.setSliderStyle(juce::Slider::LinearHorizontal);
    fade.setTooltip("Segundos de fundido; se limita para canciones cortas. 0 desactiva la superposicion.");
    fade.onValueChange = [this] { player.setFadeSeconds(fade.getValue()); };
    const juce::StringArray names { "Graves", "Medios", "Agudos" };
    for (size_t i = 0; i < 3; ++i)
    {
        eqLabels[i].setText(names[static_cast<int>(i)], juce::dontSendNotification);
        eqLabels[i].setJustificationType(juce::Justification::centred);
        eq[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        eq[i].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        eq[i].setRange(-12.0, 12.0, 0.1);
        eq[i].setTextValueSuffix(" dB");
        eq[i].setDoubleClickReturnValue(true, 0.0);
        eq[i].setName(names[static_cast<int>(i)] + " personal");
        eq[i].onValueChange = [this, i] { player.setEq(static_cast<ThreeBandEQ::Band>(i), static_cast<float>(eq[i].getValue())); };
        addAndMakeVisible(eqLabels[i]);
        addAndMakeVisible(eq[i]);
    }
    reset.onClick = [this] { for (auto& slider : eq) slider.setValue(0.0, juce::sendNotificationSync); };
    refresh();
}
void PersonalControls::refresh()
{
    song.setText(player.currentPath().isEmpty() ? "Elige una cancion o pulsa Reproducir"
        : "Ahora: " + juce::File(player.currentPath()).getFileNameWithoutExtension(), juce::dontSendNotification);
    const auto format = [](double seconds) { const int value = static_cast<int>(juce::jmax(0.0, seconds));
        return juce::String(value / 60) + ":" + juce::String(value % 60).paddedLeft('0', 2); };
    juce::String text = (player.isPlaying() ? "Reproduciendo | " : "En pausa / detenido | ")
        + format(player.position()) + " / " + format(player.duration());
    if (player.incomingPath().isNotEmpty()) text += " | " + juce::String(player.isTransitioning() ? "Entrando: " : "Preparada: ")
        + juce::File(player.incomingPath()).getFileNameWithoutExtension();
    progress.setText(text, juce::dontSendNotification);
    progress.setTooltip(text);
    fade.setValue(player.getFadeSeconds(), juce::dontSendNotification);
    repeat.setToggleState(player.getRepeat(), juce::dontSendNotification);
    for (size_t i = 0; i < 3; ++i) eq[i].setValue(player.getEq(static_cast<int>(i)), juce::dontSendNotification);
}
void PersonalControls::resized()
{
    auto area = getLocalBounds().reduced(8, 0);
    song.setBounds(area.removeFromTop(28));
    progress.setBounds(area.removeFromTop(25));
    auto buttons = area.removeFromTop(32);
    play.setBounds(buttons.removeFromLeft(112).reduced(2));
    pause.setBounds(buttons.removeFromLeft(95).reduced(2));
    stop.setBounds(buttons.removeFromLeft(95).reduced(2));
    next.setBounds(buttons.removeFromLeft(100).reduced(2));
    repeat.setBounds(buttons);
    auto fadeRow = area.removeFromTop(36);
    fadeLabel.setBounds(fadeRow.removeFromLeft(170));
    fade.setBounds(fadeRow);
    auto equalizer = area.removeFromTop(104);
    const int width = equalizer.getWidth() / 3;
    for (size_t i = 0; i < 3; ++i)
    {
        auto column = i < 2 ? equalizer.removeFromLeft(width) : equalizer;
        eqLabels[i].setBounds(column.removeFromTop(20));
        eq[i].setBounds(column);
    }
    reset.setBounds(area.removeFromTop(28).withSizeKeepingCentre(155, 25));
}

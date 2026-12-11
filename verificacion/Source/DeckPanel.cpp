#include "DeckPanel.h"

DeckPanel::DeckPanel(Deck& source, const juce::String& name) : deck(source)
{
    title.setText("Reproductor " + name, juce::dontSendNotification);
    trackName.setText("Sin cancion cargada", juce::dontSendNotification);
    volume.setSliderStyle(juce::Slider::LinearHorizontal);
    volume.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 24);
    volume.setRange(0.0, 1.0, 0.01);
    volume.setValue(1.0, juce::dontSendNotification);
    volume.setTooltip("Volumen independiente de este reproductor");
    juce::Component* controls[] = {
        &title, &trackName, &loadButton, &playButton, &pauseButton, &stopButton, &volume
    };
    for (auto* control : controls) addAndMakeVisible(control);
    const juce::StringArray names { "Graves", "Medios", "Agudos" };
    for (size_t band = 0; band < eqControls.size(); ++band)
    {
        auto& slider = eqControls[band];
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        slider.setRange(-12.0, 12.0, 0.1);
        slider.setValue(0.0, juce::dontSendNotification);
        slider.setTextValueSuffix(" dB");
        slider.setDoubleClickReturnValue(true, 0.0);
        slider.setName(names[static_cast<int>(band)]);
        slider.setTooltip("0 dB conserva el nivel. Doble clic para restablecer.");
        slider.onValueChange = [this, band] {
            if (onEqChange) onEqChange(static_cast<ThreeBandEQ::Band>(band),
                static_cast<float>(eqControls[band].getValue()));
        };
        eqLabels[band].setText(names[static_cast<int>(band)], juce::dontSendNotification);
        eqLabels[band].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(slider);
        addAndMakeVisible(eqLabels[band]);
    }
    addAndMakeVisible(resetEq);
    resetEq.onClick = [this] {
        for (auto& slider : eqControls) slider.setValue(0.0, juce::sendNotificationSync);
    };
    playButton.setEnabled(false);
    pauseButton.setEnabled(false);
    stopButton.setEnabled(false);
    loadButton.onClick = [this] { if (onLoad) onLoad(); };
    playButton.onClick = [this] { if (deck.play() && onPlay) onPlay(); };
    pauseButton.onClick = [this] { deck.pause(); if (onPauseOrStop) onPauseOrStop(); };
    stopButton.onClick = [this] { deck.stop(); if (onPauseOrStop) onPauseOrStop(); };
    volume.onValueChange = [this] {
        if (onVolumeChange) onVolumeChange(static_cast<float>(volume.getValue()));
    };
}

void DeckPanel::showLoadedTrack(const juce::String& filename)
{
    trackName.setText(filename, juce::dontSendNotification);
    trackName.setTooltip(filename);
    playButton.setEnabled(true);
    pauseButton.setEnabled(true);
    stopButton.setEnabled(true);
}
void DeckPanel::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xff202632));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
}
void DeckPanel::resized()
{
    auto area = getLocalBounds().reduced(10);
    auto top = area.removeFromTop(30);
    loadButton.setBounds(top.removeFromRight(140));
    title.setBounds(top);
    trackName.setBounds(area.removeFromTop(30));
    auto buttons = area.removeFromTop(30);
    const int width = buttons.getWidth() / 3;
    playButton.setBounds(buttons.removeFromLeft(width).reduced(2, 0));
    pauseButton.setBounds(buttons.removeFromLeft(width).reduced(2, 0));
    stopButton.setBounds(buttons.reduced(2, 0));
    volume.setBounds(area.removeFromTop(32));
    auto equalizer = area.removeFromTop(102);
    const int eqWidth = equalizer.getWidth() / 3;
    for (size_t band = 0; band < eqControls.size(); ++band)
    {
        auto cell = band < 2 ? equalizer.removeFromLeft(eqWidth) : equalizer;
        eqLabels[band].setBounds(cell.removeFromTop(20));
        eqControls[band].setBounds(cell);
    }
    resetEq.setBounds(area.removeFromTop(26).withSizeKeepingCentre(150, 24));
}

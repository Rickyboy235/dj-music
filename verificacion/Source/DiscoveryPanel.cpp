#include "DiscoveryPanel.h"

DiscoveryPanel::DiscoveryPanel()
{
    for (juce::Component* c : std::initializer_list<juce::Component*>{ &heading, &note, &artistLabel, &genreLabel,
        &status, &artist, &genre, &kind, &useSong, &search, &open, &list }) addAndMakeVisible(c);
    heading.setText("Descubrir titulos", juce::dontSendNotification);
    note.setText("Catalogo MusicBrainz | requiere internet", juce::dontSendNotification);
    artistLabel.setText("Artista", juce::dontSendNotification);
    genreLabel.setText("Genero / etiqueta", juce::dontSendNotification);
    artist.setInputRestrictions(120);
    genre.setInputRestrictions(80);
    artist.setTextToShowWhenEmpty("Ejemplo: Daft Punk", juce::Colours::grey);
    genre.setTextToShowWhenEmpty("Ejemplo: electronic", juce::Colours::grey);
    kind.addItem("Otras canciones del artista", 1);
    kind.addItem("Otros artistas del genero", 2);
    kind.setSelectedId(1, juce::dontSendNotification);
    list.setModel(this);
    list.setRowHeight(78);
    list.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff202632));
    status.setJustificationType(juce::Justification::topLeft);
    status.setText("Solo titulos y artistas. Los audios se importan por separado.", juce::dontSendNotification);
    useSong.onClick = [this] { if (onUseSong) onUseSong(); };
    search.onClick = [this] { if (onSearch) onSearch(artist.getText().trim(), genre.getText().trim(), kind.getSelectedId() == 2); };
    open.onClick = [this] {
        const int row = list.getSelectedRow();
        if (row >= 0 && row < static_cast<int>(items.size()) && MusicDiscovery::validId(items[static_cast<size_t>(row)].recordingId))
            juce::URL("https://musicbrainz.org/recording/" + items[static_cast<size_t>(row)].recordingId).launchInDefaultBrowser();
    };
    open.setEnabled(false);
}
void DiscoveryPanel::useMetadata(const SongMetadata& song)
{
    artist.setText(song.artist, false);
    genre.setText(song.genre, false);
    status.setText(song.artist.isEmpty() ? "El archivo no indica artista; puedes escribirlo."
        : "Datos de " + song.title + ". Puedes corregir artista y genero.", juce::dontSendNotification);
}
void DiscoveryPanel::setBusy(bool busy)
{
    search.setEnabled(!busy);
    useSong.setEnabled(!busy);
    artist.setEnabled(!busy);
    genre.setEnabled(!busy);
    kind.setEnabled(!busy);
    if (busy) status.setText("Consultando titulos en MusicBrainz...", juce::dontSendNotification);
}
void DiscoveryPanel::showResult(const DiscoveryResult& result)
{
    setBusy(false);
    if (result.error.isEmpty())
    {
        items = result.songs;
        list.updateContent();
        if (!items.empty()) list.selectRow(0);
        list.repaint();
        status.setText(result.notice.isEmpty() ? juce::String(static_cast<int>(items.size()))
            + " titulos para descubrir. No estan descargados." : result.notice, juce::dontSendNotification);
    }
    else status.setText(result.error, juce::dontSendNotification);
    open.setEnabled(!items.empty());
}
void DiscoveryPanel::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(items.size())) return;
    const auto& song = items[static_cast<size_t>(row)];
    if (selected) g.fillAll(juce::Colour(0xff365d92));
    g.setColour(juce::Colours::white);
    g.drawText(song.title, 8, 2, width - 16, 24, juce::Justification::centredLeft, true);
    g.drawText(song.artist, 8, 26, width - 16, 22, juce::Justification::centredLeft, true);
    g.setColour(juce::Colour(0xffc5d3e0));
    g.drawFittedText(song.reason, 8, 49, width - 16, height - 51, juce::Justification::topLeft, 2);
}
void DiscoveryPanel::resized()
{
    auto area = getLocalBounds();
    heading.setBounds(area.removeFromTop(24));
    note.setBounds(area.removeFromTop(27));
    artistLabel.setBounds(area.removeFromTop(20));
    artist.setBounds(area.removeFromTop(28));
    genreLabel.setBounds(area.removeFromTop(20));
    genre.setBounds(area.removeFromTop(28));
    area.removeFromTop(6);
    kind.setBounds(area.removeFromTop(30));
    auto buttons = area.removeFromTop(34);
    useSong.setBounds(buttons.removeFromLeft(120).reduced(2));
    search.setBounds(buttons.reduced(2));
    status.setBounds(area.removeFromBottom(63));
    open.setBounds(area.removeFromBottom(30));
    area.removeFromBottom(6);
    list.setBounds(area);
}

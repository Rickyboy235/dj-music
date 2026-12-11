#include "MainComponent.h"

bool MainComponent::canEditPlaylists() const
{
    // Los trabajos de importacion conservan el indice de la lista de destino.
    // Impedimos cambios estructurales hasta que el trabajo o dialogo termine.
    return !storageBusy && !chooser && !playlistDialogOpen;
}

void MainComponent::updatePlaylistActions()
{
    const bool ready = canEditPlaylists();
    const bool selected = PlaylistEdits::contains(playlists, playlistSelector.getSelectedItemIndex());
    createButton.setEnabled(ready);
    renameButton.setEnabled(ready && selected);
    deleteListButton.setEnabled(ready && selected);
    removeTracksButton.setEnabled(ready && selected && trackList.getNumSelectedRows() > 0);
    importButton.setEnabled(ready && selected);
    conserveButton.setEnabled(ready);
}

void MainComponent::renamePlaylist()
{
    if (!canEditPlaylists()) return;
    const int index = playlistSelector.getSelectedItemIndex();
    const auto result = PlaylistEdits::rename(playlists, index, playlistName.getText());
    if (result.failed()) { status.setText(result.getErrorMessage(), juce::dontSendNotification); return; }
    refreshPlaylists(index);
    playlistName.clear();
    saveLibrary();
    status.setText("Lista renombrada: " + playlists[static_cast<size_t>(index)].name, juce::dontSendNotification);
}

void MainComponent::playlistContentsChanged()
{
    if (cancelAnalysis) cancelAnalysis->store(true);
    ++analysisGeneration;
    analysisProgress.clear();
    analyseButton.setEnabled(true);
    trackList.deselectAllRows();
    trackList.updateContent(); trackList.repaint();
    resetQueue();
    updatePlaylistActions();
    saveLibrary();
}

void MainComponent::deletePlaylist()
{
    if (!canEditPlaylists()) return;
    const int index = playlistSelector.getSelectedItemIndex();
    if (!PlaylistEdits::contains(playlists, index)) return;
    const auto name = playlists[static_cast<size_t>(index)].name;
    playlistDialogOpen = true; updatePlaylistActions();
    juce::Component::SafePointer<MainComponent> safe(this);
    juce::AlertWindow::showAsync(juce::MessageBoxOptions()
        .withIconType(juce::AlertWindow::QuestionIcon).withTitle("Eliminar lista")
        .withMessage("Eliminar la lista \"" + name + "\"?\nLos archivos de musica y la cola actual se conservan.")
        .withButton("Eliminar lista").withButton("Cancelar").withAssociatedComponent(this),
        [safe, index, name](int result) {
            if (!safe) return;
            safe->playlistDialogOpen = false;
            if (result == 1 && !safe->storageBusy && PlaylistEdits::contains(safe->playlists, index)
                && safe->playlists[static_cast<size_t>(index)].name == name)
            {
                PlaylistEdits::erase(safe->playlists, index);
                safe->refreshPlaylists(index);
                safe->playlistContentsChanged();
                safe->status.setText("Lista eliminada: " + name + ". Archivos conservados.", juce::dontSendNotification);
            }
            safe->updatePlaylistActions();
        });
}

void MainComponent::removeSelectedTracks()
{
    if (!canEditPlaylists()) return;
    const int index = playlistSelector.getSelectedItemIndex();
    const auto* playlist = currentPlaylist();
    if (!playlist) return;
    juce::StringArray paths;
    const auto selected = trackList.getSelectedRows();
    for (int i = 0; i < selected.size(); ++i) {
        const int row = selected[i];
        if (row >= 0 && row < playlist->tracks.size()) paths.add(playlist->tracks[row]);
    }
    const int removed = PlaylistEdits::removeTracks(playlists, index, paths);
    if (removed == 0) return;
    playlistContentsChanged();
    status.setText(juce::String(removed) + " cancion(es) quitadas de esta lista. Archivos y cola conservados.", juce::dontSendNotification);
}

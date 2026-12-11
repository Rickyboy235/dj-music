#include "MainComponent.h"

void MainComponent::initializeStorage()
{
    const auto overridePath = juce::SystemStats::getEnvironmentVariable("DJMUSIC_DATA_DIR", {});
    const auto root = juce::File::isAbsolutePath(overridePath)
        ? juce::File(overridePath).getChildFile("Media")
        : juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("DJ Music").getChildFile("Biblioteca");
    mediaLibrary = std::make_shared<ManagedLibrary>(root);
    const auto created = root.createDirectory();
    const auto location = "Biblioteca: " + root.getFullPathName();
    storageLocation.setText(location, juce::dontSendNotification);
    storageLocation.setTooltip(location + (created.failed() ? " | No se pudo crear la carpeta." : ""));
}

void MainComponent::conserveExisting()
{
    if (storageBusy) return;
    juce::StringArray paths;
    for (const auto& playlist : playlists) paths.addArray(playlist.tracks);
    for (const auto& item : personal.queue.entries()) paths.add(item.path);
    paths.addArray(personal.getRepeatPaths());
    for (const auto& path : { loadedA, loadedB, personal.currentPath(), personal.incomingPath() })
        if (path.isNotEmpty()) paths.add(path);
    paths.removeDuplicates(false);
    juce::Array<juce::File> files;
    for (const auto& path : paths)
        if (!mediaLibrary->owns(juce::File(path))) files.add(juce::File(path));
    if (files.isEmpty()) { status.setText("Las referencias actuales ya tienen copias en la biblioteca.", juce::dontSendNotification); return; }
    if (cancelAnalysis) cancelAnalysis->store(true);
    ++analysisGeneration;
    analyseButton.setEnabled(true);
    copyIntoLibrary(files, -1, true);
}

void MainComponent::copyIntoLibrary(const juce::Array<juce::File>& files, int playlistIndex, bool migrate)
{
    if (storageBusy || files.isEmpty()) return;
    storageBusy = true;
    importButton.setEnabled(false);
    conserveButton.setEnabled(false);
    cancelStorage = std::make_shared<std::atomic<bool>>(false);
    const auto cancellation = cancelStorage;
    const auto storage = mediaLibrary;
    status.setText("Copiando a la biblioteca propia...", juce::dontSendNotification);
    juce::Component::SafePointer<MainComponent> safeThis(this);
    storagePool.addJob([safeThis, files, playlistIndex, migrate, cancellation, storage] {
        int done = 0, succeeded = 0, failed = 0;
        for (const auto& file : files)
        {
            if (cancellation->load()) break;
            const auto result = storage->importFile(file, [cancellation] { return cancellation->load(); });
            if (cancellation->load()) break;
            ++done;
            if (result.succeeded()) ++succeeded; else ++failed;
            juce::MessageManager::callAsync([safeThis, result, source = file.getFullPathName(), done,
                total = files.size(), succeeded, failed, playlistIndex, migrate] {
                if (!safeThis) return;
                if (result.succeeded())
                {
                    const auto path = result.file.getFullPathName();
                    if (migrate) safeThis->remapStoredPath(source, path);
                    else if (playlistIndex >= 0 && playlistIndex < static_cast<int>(safeThis->playlists.size()))
                    {
                        auto& tracks = safeThis->playlists[static_cast<size_t>(playlistIndex)].tracks;
                        if (!tracks.contains(path))
                        {
                            tracks.add(path);
                            if (safeThis->isPersonal())
                                safeThis->personal.queue.appendAutomatic({ path }, safeThis->personal.getOrder(),
                                    safeThis->analyses, safeThis->personal.currentPath());
                        }
                    }
                    safeThis->saveLibrary();
                    safeThis->savePersonalState();
                    safeThis->trackList.updateContent();
                    safeThis->trackList.repaint();
                    safeThis->editableQueue.refresh();
                    safeThis->resetQueue();
                }
                juce::String message = "Biblioteca propia: " + juce::String(succeeded) + " guardadas / "
                    + juce::String(total) + "; " + juce::String(failed) + " no disponibles.";
                if (!result.error.isEmpty()) message += " " + result.error;
                if (!result.warning.isEmpty()) message += " " + result.warning;
                safeThis->status.setText(message, juce::dontSendNotification);
                safeThis->status.setTooltip(message);
                if (done == total)
                {
                    safeThis->storageBusy = false;
                    safeThis->importButton.setEnabled(true);
                    safeThis->conserveButton.setEnabled(true);
                    if (migrate) safeThis->saveAnalysisCache();
                }
            });
        }
    });
}

void MainComponent::remapStoredPath(const juce::String& oldPath, const juce::String& newPath)
{
    if (oldPath == newPath) return;
    for (auto& playlist : playlists)
    {
        for (int i = 0; i < playlist.tracks.size(); ++i)
            if (playlist.tracks[i] == oldPath) playlist.tracks.set(i, newPath);
        playlist.tracks.removeDuplicates(false);
    }
    const auto reload = [&](Deck& deck, juce::String& path) {
        if (path != oldPath) return;
        const double seconds = deck.position();
        const bool playing = deck.isPlaying();
        if (deck.load(juce::File(newPath)).wasOk())
        {
            path = newPath;
            deck.seek(seconds);
            if (playing) deck.play();
        }
    };
    reload(deckA, loadedA);
    reload(deckB, loadedB);
    personal.replacePath(oldPath, newPath);
    const auto old = analyses.find(oldPath);
    if (old != analyses.end())
    {
        auto data = old->second;
        data.modified = juce::File(newPath).getLastModificationTime().toMilliseconds();
        data.bytes = juce::File(newPath).getSize();
        analyses[newPath] = data;
        analyses.erase(old);
        personal.setAnalyses(analyses);
    }
}

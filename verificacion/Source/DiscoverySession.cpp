#include "MainComponent.h"

void MainComponent::fillDiscoveryMetadata()
{
    juce::String path = referencePath();
    if (const auto* playlist = currentPlaylist())
    {
        const int row = trackList.getSelectedRow();
        if (row >= 0 && row < playlist->tracks.size()) path = playlist->tracks[row];
    }
    if (path.isEmpty())
    {
        discovery.useMetadata({});
        return;
    }
    discovery.useMetadata(MusicDiscovery::readMetadata(juce::File(path)));
}

void MainComponent::searchDiscovery(const juce::String& artist, const juce::String& genre, bool otherArtists)
{
    if ((!otherArtists && artist.isEmpty()) || (otherArtists && genre.isEmpty()))
    {
        DiscoveryResult result;
        result.error = otherArtists ? "Escribe un genero o etiqueta musical." : "Escribe un artista o usa los datos de una cancion.";
        discovery.showResult(result);
        return;
    }
    if (cancelDiscovery) cancelDiscovery->store(true);
    cancelDiscovery = std::make_shared<std::atomic<bool>>(false);
    const auto cancellation = cancelDiscovery;
    juce::StringArray paths;
    for (const auto& playlist : playlists) paths.addArray(playlist.tracks);
    paths.removeDuplicates(false);
    discovery.setBusy(true);
    juce::Component::SafePointer<MainComponent> safeThis(this);
    discoveryPool.addJob([safeThis, paths, cancellation, artist, genre, otherArtists] {
        std::vector<SongMetadata> known;
        for (const auto& path : paths)
        {
            if (cancellation->load()) return;
            known.push_back(MusicDiscovery::readMetadata(juce::File(path)));
        }
        const auto result = MusicDiscovery::search(artist, genre, otherArtists, known,
            [cancellation] { return cancellation->load(); });
        if (cancellation->load()) return;
        juce::MessageManager::callAsync([safeThis, result] {
            if (safeThis) safeThis->discovery.showResult(result);
        });
    });
}

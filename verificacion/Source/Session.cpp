#include "MainComponent.h"
#include <cmath>

namespace
{
juce::StringArray availablePaths(const Playlist* playlist)
{
    juce::StringArray paths;
    if (playlist)
        for (const auto& path : playlist->tracks)
            if (juce::File(path).existsAsFile()) paths.addIfNotAlreadyThere(path);
    return paths;
}
}

juce::String MainComponent::referencePath() const
{
    if (isPersonal()) return personal.currentPath();
    const auto& preferred = dominantIsA() ? loadedA : loadedB;
    return preferred.isNotEmpty() ? preferred : (dominantIsA() ? loadedB : loadedA);
}

void MainComponent::resetQueue()
{
    playbackQueue.reset(availablePaths(currentPlaylist()));
    playbackQueue.markSelected(loadedA);
    playbackQueue.markSelected(loadedB);
    refreshRecommendations();
}

void MainComponent::advanceTrack(bool intoA)
{
    // Desarmar primero evita intentar avanzar repetidamente ante archivos inválidos.
    (intoA ? armedA : armedB) = false;
    const auto paths = availablePaths(currentPlaylist());
    if (paths.isEmpty())
    {
        status.setText("Esta lista no tiene archivos disponibles.", juce::dontSendNotification);
        return;
    }
    const auto mode = static_cast<PlaybackQueue::Mode>(modeSelector.getSelectedId());
    auto order = playbackQueue.preview(mode, referencePath(), analyses);
    if (order.empty())
    {
        // Al completar la lista comienza otra vuelta, evitando repetir la última
        // inmediatamente cuando existe alguna alternativa.
        playbackQueue.reset(paths);
        if (paths.size() > 1) playbackQueue.markSelected(intoA ? loadedA : loadedB);
        order = playbackQueue.preview(mode, referencePath(), analyses);
    }
    for (const auto& path : order)
    {
        playbackQueue.markSelected(path);
        // No duplicar automáticamente una canción que sigue sonando en el otro deck.
        if (path == (intoA ? loadedB : loadedA) && (intoA ? deckB : deckA).isPlaying()) continue;
        if (loadPath(path, intoA, true)) return;
    }
    status.setText("No hay otra cancion reproducible disponible en esta vuelta.", juce::dontSendNotification);
    refreshRecommendations();
}

void MainComponent::refreshRecommendations()
{
    // Un archivo movido o modificado deja de utilizar su análisis antiguo.
    for (auto it = analyses.begin(); it != analyses.end();)
    {
        if (it->second.valid && !it->second.matches(juce::File(it->first))) it = analyses.erase(it);
        else ++it;
    }
    const auto paths = availablePaths(currentPlaylist());
    const auto reference = referencePath();
    auto ranked = PlaybackQueue::recommend(paths, reference, analyses);
    if (ranked.size() > 8) ranked.resize(8);
    const auto mode = isPersonal() ? personal.getOrder() : static_cast<PlaybackQueue::Mode>(modeSelector.getSelectedId());
    auto order = playbackQueue.preview(mode, reference, analyses);
    if (isPersonal())
    {
        order.clear();
        for (const auto& entry : personal.queue.entries()) order.push_back(entry.path);
    }
    juce::String queueText = "Proximas selecciones\n";
    if (order.empty()) queueText += "Siguiente iniciara una nueva vuelta.";
    else
        for (size_t i = 0; i < juce::jmin<size_t>(3, order.size()); ++i)
            queueText += juce::String(static_cast<int>(i + 1)) + ". "
                + juce::File(order[i]).getFileNameWithoutExtension() + "\n";
    juce::String progress = analysisProgress;
    if (progress.isEmpty()) progress = "Analisis local: ritmo y nivel aproximados.";
    if (mode == PlaybackQueue::intelligent && ranked.empty())
        progress = "Sin comparacion disponible: seleccion aleatoria. " + progress;
    recommendations.update(ranked, reference.isEmpty() ? "Carga una cancion en A o B."
        : "Combinar con: " + juce::File(reference).getFileNameWithoutExtension(), queueText, progress);
}

void MainComponent::startAnalysis()
{
    const auto paths = availablePaths(currentPlaylist());
    if (paths.isEmpty())
    {
        status.setText("Agrega canciones a la lista antes de analizar.", juce::dontSendNotification);
        return;
    }
    if (cancelAnalysis) cancelAnalysis->store(true);
    cancelAnalysis = std::make_shared<std::atomic<bool>>(false);
    const auto cancellation = cancelAnalysis;
    const int generation = ++analysisGeneration;
    const auto cached = analyses;
    analyseButton.setEnabled(false);
    analysisProgress = "Analizando 0 / " + juce::String(paths.size());
    refreshRecommendations();
    juce::Component::SafePointer<MainComponent> safeThis(this);
    analysisPool.addJob([safeThis, paths, cached, cancellation, generation] {
        int done = 0;
        for (const auto& path : paths)
        {
            if (cancellation->load()) break;
            const juce::File file(path);
            const auto found = cached.find(path);
            const auto result = found != cached.end() && found->second.matches(file) && found->second.gridAnalysed
                ? found->second : MusicAnalysis::analyse(file, [cancellation] { return cancellation->load(); });
            if (cancellation->load()) break;
            ++done;
            juce::MessageManager::callAsync([safeThis, path, result, done, total = paths.size(), generation] {
                if (!safeThis || generation != safeThis->analysisGeneration) return;
                safeThis->analyses[path] = result;
                safeThis->analysisProgress = "Analizados " + juce::String(done) + " / " + juce::String(total)
                    + (done == total ? ". BPM aproximados." : "...");
                if (done == total)
                {
                    safeThis->analyseButton.setEnabled(true);
                    safeThis->saveAnalysisCache();
                    safeThis->personal.setAnalyses(safeThis->analyses);
                    if (safeThis->personal.getOrder() == PlaybackQueue::intelligent)
                    {
                        safeThis->personal.queue.reorderAutomatic(PlaybackQueue::intelligent,
                            safeThis->analyses, safeThis->personal.currentPath());
                        safeThis->editableQueue.refresh();
                        safeThis->savePersonalState();
                    }
                }
                safeThis->refreshRecommendations();
            });
        }
    });
}

void MainComponent::loadAnalysisCache()
{
    const auto cache = libraryFile().getSiblingFile("analysis.json");
    const auto data = juce::JSON::parse(cache.loadFileAsString());
    const auto* root = data.getDynamicObject();
    if (!root || (static_cast<int>(root->getProperty("version"))!=1 && static_cast<int>(root->getProperty("version"))!=2)) return;
    const auto entries = root->getProperty("tracks");
    const auto* array = entries.getArray();
    if (!array) return;
    for (const auto& entry : *array)
    {
        const auto* item = entry.getDynamicObject();
        if (!item) continue;
        const auto path = item->getProperty("path").toString();
        if (!juce::File::isAbsolutePath(path)) continue;
        TrackAnalysis result;
        result.bytes = static_cast<juce::int64>(item->getProperty("bytes"));
        result.modified = static_cast<juce::int64>(item->getProperty("modified"));
        result.bpm = static_cast<double>(item->getProperty("bpm"));
        result.confidence = static_cast<double>(item->getProperty("confidence"));
        result.rmsDb = static_cast<double>(item->getProperty("rmsDb"));
        result.duration = static_cast<double>(item->getProperty("duration"));
        result.beatOffset=static_cast<double>(item->getProperty("beatOffset"));
        result.beatConfidence=static_cast<double>(item->getProperty("beatConfidence"));
        result.gridAnalysed=static_cast<bool>(item->getProperty("gridAnalysed"));
        result.gridManual=static_cast<bool>(item->getProperty("gridManual"));
        result.gridValid=static_cast<bool>(item->getProperty("gridValid")) && std::isfinite(result.beatOffset)
            && result.beatOffset>=0 && result.beatOffset<result.duration && std::isfinite(result.beatConfidence) && result.beatConfidence>=0.35;
        result.valid = std::isfinite(result.bpm) && (result.bpm == 0.0 || (result.bpm >= 40.0 && result.bpm <= 240.0))
            && std::isfinite(result.rmsDb) && std::isfinite(result.duration) && result.duration > 0.0;
        if (result.matches(juce::File(path))) analyses[path] = result;
    }
}

void MainComponent::saveAnalysisCache()
{
    juce::Array<juce::var> entries;
    for (const auto& pair : analyses)
    {
        if (!pair.second.valid) continue;
        auto* item = new juce::DynamicObject();
        item->setProperty("path", pair.first);
        item->setProperty("bytes", pair.second.bytes);
        item->setProperty("modified", pair.second.modified);
        item->setProperty("bpm", pair.second.bpm);
        item->setProperty("confidence", pair.second.confidence);
        item->setProperty("rmsDb", pair.second.rmsDb);
        item->setProperty("duration", pair.second.duration);
        item->setProperty("beatOffset",pair.second.beatOffset);item->setProperty("beatConfidence",pair.second.beatConfidence);
        item->setProperty("gridAnalysed",pair.second.gridAnalysed);item->setProperty("gridValid",pair.second.gridValid);item->setProperty("gridManual",pair.second.gridManual);
        entries.add(juce::var(item));
    }
    auto* root = new juce::DynamicObject();
    root->setProperty("version", 2);
    root->setProperty("tracks", juce::var(entries));
    const juce::var document(root);
    const auto file = libraryFile().getSiblingFile("analysis.json");
    const auto directory = file.getParentDirectory().createDirectory();
    if (directory.failed() || !file.replaceWithText(juce::JSON::toString(document)))
        status.setText("El analisis funciona, pero no se pudo guardar su cache.", juce::dontSendNotification);
}

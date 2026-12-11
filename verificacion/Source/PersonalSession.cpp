#include "MainComponent.h"
#include <cmath>

void MainComponent::switchView()
{
    const int nextView = viewSelector.getSelectedId() == 2 ? 2 : 1;
    if (audioView.load() != nextView)
    {
        cancelDJTransition();
        if (isPersonal()) personal.pause();
        else { deckA.pause(); deckB.pause(); armedA = armedB = false; }
        audioView.store(nextView);
    }
    const bool listening = isPersonal();
    title.setText(listening ? "DJ Music | Modo personal" : "DJ Music | Modo DJ", juce::dontSendNotification);
    for (juce::Component* component : std::initializer_list<juce::Component*>{
        &panelA, &panelB, &crossfade, &crossfadeLabel, &modeSelector, &continuous, &nextButton })
        component->setVisible(!listening);
    for (juce::Component* component : std::initializer_list<juce::Component*>{
        &personalControls, &personalOrder, &useListButton, &enqueueNext, &enqueueEnd })
        component->setVisible(listening);
    const int previousSidebar = personalSidebar.getSelectedId();
    personalSidebar.clear(juce::dontSendNotification);
    if (listening) personalSidebar.addItem("En cola", 1);
    personalSidebar.addItem("Combinar archivos locales", 2);
    personalSidebar.addItem("Descubrir titulos", 3);
    personalSidebar.addItem("Espacial / experiencia 8D", 4);
    personalSidebar.addItem("Efectos: filtro, eco y sala", 5);
    if(!listening)personalSidebar.addItem("Transiciones y Sync DJ",6);
    personalSidebar.setSelectedId(previousSidebar>=3 && (previousSidebar!=6 || !listening) ? previousSidebar : listening ? 1 : 2,juce::dontSendNotification);
    spatialTarget.clear(juce::dontSendNotification);
    if (listening) spatialTarget.addItem("Audio del modo personal", 1);
    else { spatialTarget.addItem("Plato A", 2); spatialTarget.addItem("Plato B", 3); }
    spatialTarget.setSelectedId(listening ? 1 : 2, juce::dontSendNotification);
    bindSpatial();
    effectsTarget.clear(juce::dontSendNotification);
    if (listening) effectsTarget.addItem("Efectos del modo personal",1);
    else { effectsTarget.addItem("Efectos del plato A",2); effectsTarget.addItem("Efectos del plato B",3); }
    effectsTarget.setSelectedId(listening ? 1 : 2,juce::dontSendNotification);
    bindEffects();
    personalSidebar.setVisible(true);
    recommendations.setPersonalMode(listening);
    modeLabel.setText(listening ? "Orden" : "Modo", juce::dontSendNotification);
    status.setText(listening ? "Doble clic para escuchar. Puedes editar la cola a la derecha."
                             : "Carga canciones en A y B para crear una mezcla.", juce::dontSendNotification);
    resized();
    personalControls.refresh();
    editableQueue.refresh();
    refreshRecommendations();
}

void MainComponent::usePersonalList()
{
    const auto* playlist = currentPlaylist();
    if (!playlist) return;
    personal.stop();
    personal.setRepeatPaths(playlist->tracks);
    personal.setAnalyses(analyses);
    personal.queue.replace(playlist->tracks, personal.getOrder(), analyses, {});
    personal.next();
    editableQueue.refresh();
    savePersonalState();
}

void MainComponent::enqueueSelected(bool playNext)
{
    const auto* playlist = currentPlaylist();
    const int row = trackList.getSelectedRow();
    if (!playlist || row < 0 || row >= playlist->tracks.size())
    {
        status.setText("Selecciona una cancion de la biblioteca.", juce::dontSendNotification);
        return;
    }
    personal.enqueue(playlist->tracks[row], playNext);
    editableQueue.refresh();
    savePersonalState();
    status.setText(playNext ? "La cancion se reproducira despues de la actual."
                           : "Cancion agregada al final de la cola.", juce::dontSendNotification);
}

void MainComponent::loadPersonalState()
{
    const auto file = libraryFile().getSiblingFile("personal.json");
    const auto document = juce::JSON::parse(file.loadFileAsString());
    const auto* root = document.getDynamicObject();
    personal.setAnalyses(analyses);
    if (!root || static_cast<int>(root->getProperty("version")) != 1)
    {
        if (const auto* playlist = currentPlaylist())
        {
            personal.queue.replace(playlist->tracks, PlaybackQueue::random, analyses, {});
            personal.setRepeatPaths(playlist->tracks);
        }
        return;
    }
    const auto references = root->getProperty("mediaFiles");
    const auto queued = root->getProperty("queue");
    if (const auto* entries = queued.getArray())
        for (const auto& value : *entries)
            if (auto* entry = value.getDynamicObject())
                entry->setProperty("path", mediaLibrary->resolveReference(entry->getProperty("path").toString(), references));
    personal.queue.restore(queued);
    const int order = juce::jlimit(1, 3, static_cast<int>(root->getProperty("order")));
    personal.setOrder(static_cast<PlaybackQueue::Mode>(order));
    personalOrder.setSelectedId(order, juce::dontSendNotification);
    const double fade = static_cast<double>(root->getProperty("fadeSeconds"));
    if (std::isfinite(fade)) personal.setFadeSeconds(fade);
    personal.setRepeat(static_cast<bool>(root->getProperty("repeat")));
    const auto eq = root->getProperty("eq");
    if (const auto* values = eq.getArray())
        for (int i = 0; i < juce::jmin(3, values->size()); ++i)
        {
            const float value = static_cast<float>(static_cast<double>((*values)[i]));
            if (std::isfinite(value)) personal.setEq(static_cast<ThreeBandEQ::Band>(i), value);
        }
    juce::StringArray paths;
    const auto repeatPaths = root->getProperty("repeatPaths");
    if (const auto* values = repeatPaths.getArray())
        for (const auto& path : *values)
            if (juce::File::isAbsolutePath(path.toString())) paths.add(mediaLibrary->resolveReference(path.toString(), references));
    personal.setRepeatPaths(paths);
    const auto current = mediaLibrary->resolveReference(root->getProperty("current").toString(), references);
    if (juce::File::isAbsolutePath(current) && juce::File(current).existsAsFile()) personal.loadPaused(current);
}

void MainComponent::savePersonalState()
{
    if (!restoringPersonal) personalDirty = true;
}

void MainComponent::writePersonalState()
{
    if (restoringPersonal) return;
    auto* root = new juce::DynamicObject();
    root->setProperty("version", 1);
    root->setProperty("queue", personal.queueForPersistence());
    root->setProperty("current", personal.currentPath());
    root->setProperty("order", static_cast<int>(personal.getOrder()));
    root->setProperty("fadeSeconds", personal.getFadeSeconds());
    root->setProperty("repeat", personal.getRepeat());
    juce::Array<juce::var> eq;
    for (int i = 0; i < 3; ++i) eq.add(personal.getEq(i));
    root->setProperty("eq", juce::var(eq));
    juce::Array<juce::var> paths;
    for (const auto& path : personal.getRepeatPaths()) paths.add(path);
    root->setProperty("repeatPaths", juce::var(paths));
    juce::StringArray references;
    references.addArray(personal.getRepeatPaths());
    references.add(personal.currentPath());
    references.add(personal.incomingPath());
    for (const auto& item : personal.queue.entries()) references.add(item.path);
    root->setProperty("mediaFiles", mediaLibrary->relativeReferences(references));
    const juce::var document(root);
    const auto file = libraryFile().getSiblingFile("personal.json");
    const auto directory = file.getParentDirectory().createDirectory();
    if (directory.failed() || !file.replaceWithText(juce::JSON::toString(document)))
        status.setText("No se pudo guardar la cola personal.", juce::dontSendNotification);
    personalDirty = false;
    personalSaveTicks = 0;
}

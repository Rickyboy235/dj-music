#include "MainComponent.h"

MainComponent::MainComponent()
{
    initializeStorage();
    title.setText("DJ Music | Biblioteca y modo DJ", juce::dontSendNotification);
    status.setText("Selecciona una cancion y cargala en A o B.", juce::dontSendNotification);
    volumeLabel.setText("Volumen general", juce::dontSendNotification);
    outputStatus.setText("Salida: normal", juce::dontSendNotification);
    outputStatus.setTooltip("Si el nivel es alto, baja el volumen general o el ecualizador.");
    crossfadeLabel.setText("A  <---  Crossfader  --->  B", juce::dontSendNotification);
    modeLabel.setText("Modo", juce::dontSendNotification);
    viewSelector.addItem("Modo personal", 1);
    viewSelector.addItem("Modo DJ", 2);
    viewSelector.setSelectedId(1, juce::dontSendNotification);
    personalOrder.addItem("En orden", PlaybackQueue::manual);
    personalOrder.addItem("Aleatorio", PlaybackQueue::random);
    personalOrder.addItem("Inteligente", PlaybackQueue::intelligent);
    personalOrder.setSelectedId(PlaybackQueue::random, juce::dontSendNotification);
    personalSidebar.addItem("En cola", 1);
    personalSidebar.addItem("Sugerencias locales", 2);
    personalSidebar.setSelectedId(1, juce::dontSendNotification);
    modeSelector.addItem("Manual", PlaybackQueue::manual);
    modeSelector.addItem("Aleatorio", PlaybackQueue::random);
    modeSelector.addItem("Inteligente", PlaybackQueue::intelligent);
    modeSelector.setSelectedId(PlaybackQueue::manual, juce::dontSendNotification);
    continuous.setEnabled(false);
    playlistName.setTextToShowWhenEmpty("Nombre para crear o renombrar una lista", juce::Colours::grey);
    trackList.setModel(this);
    trackList.setRowHeight(36);
    trackList.setMultipleSelectionEnabled(true);
    trackList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff202632));
    volume.setSliderStyle(juce::Slider::LinearHorizontal);
    volume.setTextBoxStyle(juce::Slider::TextBoxRight, false, 65, 24);
    volume.setRange(0.0, 1.0, 0.01);
    volume.setValue(0.7, juce::dontSendNotification);
    crossfade.setSliderStyle(juce::Slider::LinearHorizontal);
    crossfade.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    crossfade.setRange(0.0, 1.0, 0.001);
    crossfade.setValue(0.0, juce::dontSendNotification);
    crossfade.setDoubleClickReturnValue(true, 0.5);
    juce::Component* controls[] = {
        &title, &status, &volumeLabel, &playlistSelector, &playlistName,
        &createButton, &renameButton, &deleteListButton, &removeTracksButton, &importButton, &volume, &trackList,
        &crossfadeLabel, &crossfade, &panelA, &panelB, &outputStatus,
        &modeLabel, &modeSelector, &continuous, &nextButton, &analyseButton, &recommendations,
        &viewSelector, &personalOrder, &personalSidebar, &useListButton, &enqueueNext, &enqueueEnd,
        &personalControls, &editableQueue, &storageLocation, &openStorage, &conserveButton, &discovery,
        &spatialViewport, &spatialTarget, &recordButton, &finishButton, &exportButton, &recordingsButton, &recordingStatus,
        &effectsViewport, &effectsTarget, &transitionsViewport
    };
    for (auto* control : controls) addAndMakeVisible(control);
    initializeRecording();
    initializeEffects();
    initializeTransitions();
    createButton.onClick = [this] { createPlaylist(); };
    renameButton.onClick = [this] { renamePlaylist(); };
    deleteListButton.onClick = [this] { deletePlaylist(); };
    removeTracksButton.onClick = [this] { removeSelectedTracks(); };
    renameButton.setTooltip("Selecciona una lista, escribe su nuevo nombre arriba y pulsa Renombrar lista.");
    deleteListButton.setTooltip("Elimina la lista; conserva sus archivos de musica y la cola actual.");
    removeTracksButton.setTooltip("Quita las canciones seleccionadas de esta lista. Ctrl o Mayus para seleccionar varias. Conserva los archivos y la cola actual.");
    importButton.onClick = [this] { importMusic(); };
    openStorage.onClick = [this] {
        const auto folder = mediaLibrary->directory();
        if (folder.createDirectory().wasOk()) folder.revealToUser();
        else status.setText("No se pudo abrir la carpeta de biblioteca.", juce::dontSendNotification);
    };
    conserveButton.onClick = [this] { conserveExisting(); };
    discovery.onUseSong = [this] { fillDiscoveryMetadata(); };
    discovery.onSearch = [this](const juce::String& artist, const juce::String& genre, bool otherArtists) {
        searchDiscovery(artist, genre, otherArtists);
    };
    panelA.onLoad = [this] { loadTrack(trackList.getSelectedRow(), deckA, panelA, false); };
    panelB.onLoad = [this] { loadTrack(trackList.getSelectedRow(), deckB, panelB, false); };
    panelA.onVolumeChange = [this](float value) { mixer.setVolumeA(value); };
    panelB.onVolumeChange = [this](float value) { mixer.setVolumeB(value); };
    panelA.onEqChange = [this](ThreeBandEQ::Band band, float db) { mixer.setEqA(band, db); };
    panelB.onEqChange = [this](ThreeBandEQ::Band band, float db) { mixer.setEqB(band, db); };
    panelA.onPlay = [this] { transitions.cancel(); armedA = true; playbackQueue.markSelected(loadedA); refreshRecommendations(); };
    panelB.onPlay = [this] { transitions.cancel(); armedB = true; playbackQueue.markSelected(loadedB); refreshRecommendations(); };
    panelA.onPauseOrStop = [this] { cancelDJTransition(); armedA = false; };
    panelB.onPauseOrStop = [this] { cancelDJTransition(); armedB = false; };
    nextButton.onClick = [this] { advanceTrack(dominantIsA()); };
    analyseButton.onClick = [this] { startAnalysis(); };
    modeSelector.onChange = [this] {
        const bool automatic = modeSelector.getSelectedId() != PlaybackQueue::manual;
        continuous.setEnabled(automatic);
        continuous.setToggleState(automatic, juce::dontSendNotification);
        resetQueue();
        if (modeSelector.getSelectedId() == PlaybackQueue::intelligent) startAnalysis();
    };
    recommendations.onLoad = [this](const juce::String& path, bool intoA) {
        if (isPersonal()) { personal.enqueue(path, intoA); }
        else loadPath(path, intoA, false);
    };
    viewSelector.onChange = [this] { switchView(); };
    personalSidebar.onChange = [this] { resized(); };
    useListButton.onClick = [this] { usePersonalList(); };
    enqueueNext.onClick = [this] { enqueueSelected(true); };
    enqueueEnd.onClick = [this] { enqueueSelected(false); };
    editableQueue.onChange = [this] { savePersonalState(); };
    personal.onChange = [this] {
        personalControls.refresh();
        editableQueue.refresh();
        refreshRecommendations();
        savePersonalState();
    };
    personalOrder.onChange = [this] {
        personal.setOrder(static_cast<PlaybackQueue::Mode>(personalOrder.getSelectedId()));
        const auto* playlist = currentPlaylist();
        personal.queue.reorderAutomatic(personal.getOrder(), analyses, personal.currentPath(),
            playlist ? playlist->tracks : juce::StringArray());
        editableQueue.refresh();
        savePersonalState();
        if (personal.getOrder() == PlaybackQueue::intelligent) startAnalysis();
    };
    volume.onValueChange = [this] {
        mixer.setMasterVolume(static_cast<float>(volume.getValue()));
        personal.setMasterVolume(static_cast<float>(volume.getValue()));
    };
    crossfade.onValueChange = [this] {
        transitions.cancel(); wasAutomating = false;
        mixer.setCrossfade(static_cast<float>(crossfade.getValue()));
        refreshRecommendations();
    };
    playlistSelector.onChange = [this] {
        trackList.deselectAllRows();
        trackList.updateContent();
        trackList.repaint();
        updatePlaylistActions();
        resetQueue();
        if (modeSelector.getSelectedId() == PlaybackQueue::intelligent) startAnalysis();
    };
    loadLibrary();
    loadAnalysisCache();
    if (playlists.empty() && !libraryFile().existsAsFile()) playlists.push_back({ "Mi primera lista", {} });
    refreshPlaylists();
    loadPersonalState();
    restoringPersonal = false;
    switchView();
    setSize(1180, 740);
    setAudioChannels(0, 2);
    startTimerHz(10);
}

MainComponent::~MainComponent()
{
    stopTimer();
    recorder.stop();
    exportPool.removeAllJobs(false, -1);
    saveSpatial();
    saveEffects();
    saveTransitionSettings();
    if(cancelBeatAnalysis)cancelBeatAnalysis->store(true);
    beatAnalysisPool.removeAllJobs(true,5000);
    writePersonalState();
    if (cancelStorage) cancelStorage->store(true);
    storagePool.removeAllJobs(true, 5000);
    if (cancelDiscovery) cancelDiscovery->store(true);
    discoveryPool.removeAllJobs(true, 5000);
    if (cancelAnalysis) cancelAnalysis->store(true);
    analysisPool.removeAllJobs(true, 5000);
    shutdownAudio();
    trackList.setModel(nullptr);
}

void MainComponent::timerCallback()
{
    updatePlaylistActions();
    spatialPanel.refresh();
    refreshTransitions();
    if (recorder.isRecording()) {
        if (recorder.hasError()) finishRecording();
        else recordingStatus.setText("REC " + juce::String(recorder.seconds(), 1) + " s | salida con efectos", juce::dontSendNotification);
    }
    if (spatialDirty && ++spatialSaveTicks >= 5) saveSpatial();
    if (effectsDirty && ++effectsSaveTicks >= 5) saveEffects();
    if(transitionSettingsDirty && ++transitionSaveTicks>=5)saveTransitionSettings();
    if (isPersonal() ? personal.consumeOverload() : mixer.consumeOverload()) overloadHold = 20;
    else if (overloadHold > 0) --overloadHold;
    outputStatus.setText(overloadHold > 0 ? "Nivel alto: baja volumen" : "Salida: normal",
                         juce::dontSendNotification);
    outputStatus.setColour(juce::Label::textColourId,
                           overloadHold > 0 ? juce::Colours::orange : juce::Colours::white);
    if (isPersonal())
    {
        personal.tick();
        personalControls.refresh();
        editableQueue.refresh();
    }
    else if (continuous.getToggleState() && modeSelector.getSelectedId() != PlaybackQueue::manual
             && !mixer.transitionActive() && transitions.state()!=DJTransitions::queued)
    {
        if (dominantIsA() && armedA && deckA.hasFinished()) advanceTrack(true);
        else if (!dominantIsA() && armedB && deckB.hasFinished()) advanceTrack(false);
    }
    if (personalDirty && ++personalSaveTicks >= 5) writePersonalState();
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    recorder.deviceChanged();
    deviceRate.store(sampleRate);
    protection.prepare(sampleRate);
    mixer.prepareToPlay(samplesPerBlockExpected, sampleRate);
    personal.prepareToPlay(samplesPerBlockExpected, sampleRate);
}
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (isPersonal()) personal.getNextAudioBlock(bufferToFill);
    else { transitions.beforeBlock(); mixer.getNextAudioBlock(bufferToFill); }
    if (bufferToFill.buffer) {
        protection.process(*bufferToFill.buffer, bufferToFill.startSample, bufferToFill.numSamples);
        recorder.push(*bufferToFill.buffer, bufferToFill.startSample, bufferToFill.numSamples);
    }
}
void MainComponent::releaseResources() { deviceRate.store(0); recorder.deviceChanged(); mixer.releaseResources(); personal.releaseResources(); }
void MainComponent::paint(juce::Graphics& g) { g.fillAll(juce::Colour(0xff151922)); }

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(20);
    auto heading = area.removeFromTop(42);
    viewSelector.setBounds(heading.removeFromRight(195).withSizeKeepingCentre(195, 30));
    heading.removeFromRight(8);
    openStorage.setBounds(heading.removeFromRight(90).withSizeKeepingCentre(90, 28));
    title.setBounds(heading.removeFromTop(21));
    storageLocation.setBounds(heading);
    auto recordingRow = area.removeFromBottom(36);
    recordButton.setBounds(recordingRow.removeFromLeft(125));
    finishButton.setBounds(recordingRow.removeFromLeft(95));
    exportButton.setBounds(recordingRow.removeFromLeft(170));
    recordingsButton.setBounds(recordingRow.removeFromLeft(100));
    recordingStatus.setBounds(recordingRow);
    area.removeFromBottom(8);
    area.removeFromTop(10);
    auto createRow = area.removeFromTop(34);
    createButton.setBounds(createRow.removeFromRight(130));
    createRow.removeFromRight(10);
    renameButton.setBounds(createRow.removeFromRight(145));
    createRow.removeFromRight(10);
    playlistName.setBounds(createRow);
    area.removeFromTop(12);
    auto playlistRow = area.removeFromTop(34);
    importButton.setBounds(playlistRow.removeFromRight(160));
    playlistRow.removeFromRight(10);
    removeTracksButton.setBounds(playlistRow.removeFromRight(145));
    playlistRow.removeFromRight(10);
    deleteListButton.setBounds(playlistRow.removeFromRight(130));
    playlistRow.removeFromRight(10);
    playlistSelector.setBounds(playlistRow);
    area.removeFromTop(8);
    auto sessionRow = area.removeFromTop(32);
    modeLabel.setBounds(sessionRow.removeFromLeft(45));
    if (isPersonal())
    {
        personalOrder.setBounds(sessionRow.removeFromLeft(140));
        sessionRow.removeFromLeft(8);
        useListButton.setBounds(sessionRow.removeFromLeft(140));
        enqueueNext.setBounds(sessionRow.removeFromLeft(155));
        enqueueEnd.setBounds(sessionRow.removeFromLeft(150));
        sessionRow.removeFromLeft(8);
        analyseButton.setBounds(sessionRow.removeFromLeft(140));
    }
    else
    {
        modeSelector.setBounds(sessionRow.removeFromLeft(145));
        sessionRow.removeFromLeft(10);
        continuous.setBounds(sessionRow.removeFromLeft(225));
        nextButton.setBounds(sessionRow.removeFromLeft(120));
        sessionRow.removeFromLeft(10);
        analyseButton.setBounds(sessionRow.removeFromLeft(145));
    }
    sessionRow.removeFromLeft(8);
    conserveButton.setBounds(sessionRow.removeFromLeft(170));
    area.removeFromTop(8);
    auto sidebar = area.removeFromRight(300);
    personalSidebar.setBounds(sidebar.removeFromTop(30));
    sidebar.removeFromTop(8);
    recommendations.setBounds(sidebar);
    editableQueue.setBounds(sidebar);
    discovery.setBounds(sidebar);
    auto spatialArea = sidebar;
    spatialTarget.setBounds(spatialArea.removeFromTop(30));
    spatialViewport.setBounds(spatialArea);
    spatialPanel.setSize(juce::jmax(1, spatialArea.getWidth() - 14), 551);
    spatialViewport.setVisible(personalSidebar.getSelectedId() == 4);
    spatialTarget.setVisible(personalSidebar.getSelectedId() == 4);
    spatialPanel.setVisible(personalSidebar.getSelectedId() == 4);
    auto effectsArea = sidebar;
    effectsTarget.setBounds(effectsArea.removeFromTop(30));
    effectsViewport.setBounds(effectsArea);
    effectsPanel.setSize(juce::jmax(1,effectsArea.getWidth()-14),680);
    effectsTarget.setVisible(personalSidebar.getSelectedId() == 5);
    effectsViewport.setVisible(personalSidebar.getSelectedId() == 5);
    transitionsViewport.setBounds(sidebar);
    transitionsPanel.setSize(juce::jmax(1,sidebar.getWidth()-14),740);
    transitionsViewport.setVisible(!isPersonal() && personalSidebar.getSelectedId()==6);
    recommendations.setVisible(personalSidebar.getSelectedId() == 2);
    editableQueue.setVisible(isPersonal() && personalSidebar.getSelectedId() == 1);
    discovery.setVisible(personalSidebar.getSelectedId() == 3);
    area.removeFromRight(12);
    if (isPersonal())
    {
        status.setBounds(area.removeFromBottom(25));
        auto volumeRow = area.removeFromBottom(34);
        volumeLabel.setBounds(volumeRow.removeFromLeft(130));
        outputStatus.setBounds(volumeRow.removeFromRight(220));
        volume.setBounds(volumeRow);
        personalControls.setBounds(area.removeFromBottom(260));
        area.removeFromBottom(10);
        trackList.setBounds(area);
        return;
    }
    auto bottom = area.removeFromBottom(398);
    trackList.setBounds(area);
    bottom.removeFromTop(12);
    auto decks = bottom.removeFromTop(272);
    const int panelWidth = (decks.getWidth() - 12) / 2;
    panelA.setBounds(decks.removeFromLeft(panelWidth));
    decks.removeFromLeft(12);
    panelB.setBounds(decks);
    auto crossfadeRow = bottom.removeFromTop(38);
    crossfadeLabel.setBounds(crossfadeRow.removeFromLeft(205));
    crossfade.setBounds(crossfadeRow);
    auto volumeRow = bottom.removeFromTop(34);
    volumeLabel.setBounds(volumeRow.removeFromLeft(130));
    outputStatus.setBounds(volumeRow.removeFromRight(220));
    volume.setBounds(volumeRow);
    status.setBounds(bottom);
}

Playlist* MainComponent::currentPlaylist()
{
    const int index = playlistSelector.getSelectedItemIndex();
    if (index < 0 || index >= static_cast<int>(playlists.size())) return nullptr;
    return &playlists[static_cast<size_t>(index)];
}
void MainComponent::createPlaylist()
{
    if (!canEditPlaylists()) return;
    const auto name = playlistName.getText().trim();
    const auto valid = PlaylistEdits::validateName(playlists, name);
    if (valid.failed()) {
        status.setText(valid.getErrorMessage(), juce::dontSendNotification);
        return;
    }
    playlists.push_back({ name, {} });
    refreshPlaylists(static_cast<int>(playlists.size()) - 1);
    playlistName.clear();
    status.setText("Lista creada: " + name, juce::dontSendNotification);
    saveLibrary();
}
void MainComponent::refreshPlaylists(int selected)
{
    playlistSelector.clear(juce::dontSendNotification);
    for (size_t i = 0; i < playlists.size(); ++i)
        playlistSelector.addItem(playlists[i].name, static_cast<int>(i) + 1);
    playlistSelector.setTextWhenNothingSelected("Crea una lista para agregar musica");
    if (!playlists.empty())
        playlistSelector.setSelectedItemIndex(juce::jlimit(0, static_cast<int>(playlists.size()) - 1, selected), juce::dontSendNotification);
    // Tambien actualiza la biblioteca cuando se elimina la ultima lista.
    if (playlistSelector.onChange) playlistSelector.onChange();
}
void MainComponent::importMusic()
{
    const int targetIndex = playlistSelector.getSelectedItemIndex();
    if (targetIndex < 0 || !canEditPlaylists()) return;
    chooser = std::make_unique<juce::FileChooser>("Selecciona canciones",
        juce::File(), "*.mp3;*.wav;*.flac;*.ogg;*.aiff;*.aif");
    const int flags = juce::FileBrowserComponent::openMode
        | juce::FileBrowserComponent::canSelectFiles
        | juce::FileBrowserComponent::canSelectMultipleItems;
    juce::Component::SafePointer<MainComponent> safeThis(this);
    chooser->launchAsync(flags, [safeThis, targetIndex](const juce::FileChooser& dialog) {
        if (safeThis == nullptr) return;
        const auto files = dialog.getResults();
        safeThis->chooser.reset();
        if (!files.isEmpty()) safeThis->copyIntoLibrary(files, targetIndex, false);
    });
}
int MainComponent::getNumRows()
{
    if (auto* playlist = currentPlaylist()) return playlist->tracks.size();
    return 0;
}
void MainComponent::paintListBoxItem(int rowNumber, juce::Graphics& g,
                                     int width, int height, bool rowIsSelected)
{
    auto* playlist = currentPlaylist();
    if (playlist == nullptr || rowNumber < 0 || rowNumber >= playlist->tracks.size()) return;
    if (rowIsSelected) g.fillAll(juce::Colour(0xff365d92));
    const juce::File file(playlist->tracks[rowNumber]);
    g.setColour(juce::Colours::white);
    g.drawText(juce::String(rowNumber + 1) + ".  " + file.getFileName(),
               12, 0, width - 24, height, juce::Justification::centredLeft, true);
}
void MainComponent::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (isPersonal())
    {
        if (auto* playlist = currentPlaylist())
            if (row >= 0 && row < playlist->tracks.size()) personal.playNow(playlist->tracks[row]);
    }
    else loadTrack(row, deckA, panelA, true);
}
void MainComponent::loadTrack(int row, Deck& deck, DeckPanel& panel, bool startPlaying)
{
    auto* playlist = currentPlaylist();
    if (row < 0) {
        status.setText("Selecciona una cancion.", juce::dontSendNotification);
        return;
    }
    if (playlist == nullptr || row < 0 || row >= playlist->tracks.size()) return;
    const juce::File file(playlist->tracks[row]);
    loadPath(file.getFullPathName(), &deck == &deckA, startPlaying);
    juce::ignoreUnused(panel);
}

bool MainComponent::loadPath(const juce::String& path, bool intoA, bool startPlaying)
{
    cancelDJTransition();
    auto& deck = intoA ? deckA : deckB;
    auto& panel = intoA ? panelA : panelB;
    const juce::File file(path);
    const auto result = deck.load(file);
    if (result.failed()) {
        status.setText(result.getErrorMessage(), juce::dontSendNotification);
        return false;
    }
    (intoA ? loadedA : loadedB) = path;
    (intoA ? armedA : armedB) = false;
    panel.showLoadedTrack(file.getFileName());
    playbackQueue.markSelected(path);
    if (startPlaying) (intoA ? armedA : armedB) = deck.play();
    status.setText("Cancion cargada: " + file.getFileName(), juce::dontSendNotification);
    refreshRecommendations();
    return true;
}
juce::File MainComponent::libraryFile() const
{
    // Permite pruebas aisladas o una biblioteca portátil sin tocar las listas habituales.
    const auto dataDirectory = juce::SystemStats::getEnvironmentVariable("DJMUSIC_DATA_DIR", {});
    if (juce::File::isAbsolutePath(dataDirectory))
        return juce::File(dataDirectory).getChildFile("library.json");
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DJMusic").getChildFile("library.json");
}
void MainComponent::saveLibrary()
{
    juce::Array<juce::var> savedPlaylists;
    for (const auto& playlist : playlists) {
        auto* object = new juce::DynamicObject();
        object->setProperty("name", playlist.name);
        juce::Array<juce::var> savedTracks;
        for (const auto& path : playlist.tracks) savedTracks.add(juce::var(path));
        object->setProperty("tracks", juce::var(savedTracks));
        object->setProperty("mediaFiles", mediaLibrary->relativeReferences(playlist.tracks));
        savedPlaylists.add(juce::var(object));
    }
    const auto file = libraryFile();
    const auto folderResult = file.getParentDirectory().createDirectory();
    if (folderResult.failed() || !file.replaceWithText(juce::JSON::toString(juce::var(savedPlaylists))))
        status.setText("No se pudo guardar la biblioteca.", juce::dontSendNotification);
}
void MainComponent::loadLibrary()
{
    const auto file = libraryFile();
    if (!file.existsAsFile()) return;
    juce::var data;
    const auto result = juce::JSON::parse(file.loadFileAsString(), data);
    if (result.failed() || !data.isArray()) {
        status.setText("No se pudo leer la biblioteca guardada.", juce::dontSendNotification);
        return;
    }
    for (const auto& item : *data.getArray()) {
        auto* object = item.getDynamicObject();
        if (object == nullptr) continue;
        Playlist playlist;
        playlist.name = object->getProperty("name").toString().trim();
        if (playlist.name.isEmpty()) continue;
        const auto tracks = object->getProperty("tracks");
        if (const auto* paths = tracks.getArray()) {
            for (const auto& path : *paths) {
                if (path.isString() && path.toString().isNotEmpty())
                    playlist.tracks.addIfNotAlreadyThere(mediaLibrary->resolveReference(path.toString(), object->getProperty("mediaFiles")));
            }
        }
        playlists.push_back(std::move(playlist));
    }
}

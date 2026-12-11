#pragma once
#include <JuceHeader.h>
#include <memory>
#include <vector>
#include "DeckPanel.h"
#include "DJMixer.h"
#include "RecommendationPanel.h"
#include "PersonalControls.h"
#include "EditableQueuePanel.h"
#include "ManagedLibrary.h"
#include "DiscoveryPanel.h"
#include "SpatialPanel.h"
#include "AudioRecorder.h"
#include "Playlist.h"
#include "EffectsPanel.h"
#include "TransitionsPanel.h"

class MainComponent final : public juce::AudioAppComponent,
                            public juce::ListBoxModel,
                            private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;
    void paint(juce::Graphics& g) override;
    void resized() override;
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width,
                          int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    void selectedRowsChanged(int) override { updatePlaylistActions(); }
private:
    void timerCallback() override;
    void initializeRecording();
    void finishRecording();
    void exportRecording();
    void bindSpatial();
    void saveSpatial();
    void initializeEffects();
    void bindEffects();
    void saveEffects();
    void initializeTransitions();
    void analyseLoadedDecks();
    void editBeatGrid(bool intoA,double bpm,double offset,bool mark);
    void requestDJAction(bool toB,bool fade);
    void cancelDJTransition();
    void refreshTransitions();
    void saveTransitionSettings();
    BeatGrid gridFor(const juce::String& path) const;
    TransitionsPanel transitionsPanel;
    juce::Viewport transitionsViewport;
    juce::ThreadPool beatAnalysisPool { 1 };
    std::shared_ptr<std::atomic<bool>> cancelBeatAnalysis;
    int beatAnalysisGeneration = 0;
    bool transitionSettingsDirty = false, wasAutomating = false;
    int transitionSaveTicks = 0;
    DJTransitions::State lastDJState = DJTransitions::idle;
    EffectsPanel effectsPanel;
    juce::Viewport effectsViewport;
    juce::ComboBox effectsTarget;
    bool effectsDirty = false;
    int effectsSaveTicks = 0;
    juce::File recordingsFolder() const;
    AudioRecorder recorder;
    OutputProtection protection;
    std::atomic<double> deviceRate { 0 };
    SpatialPanel spatialPanel;
    juce::Viewport spatialViewport;
    juce::ComboBox spatialTarget;
    juce::TextButton recordButton { "Grabar salida" }, finishButton { "Finalizar" }, exportButton { "Exportar WAV/FLAC" }, recordingsButton { "Ver tomas" };
    juce::Label recordingStatus;
    juce::ThreadPool exportPool { 1 };
    bool exporting = false, spatialDirty = false;
    int spatialSaveTicks = 0;
    int overloadHold = 0;
    Playlist* currentPlaylist();
    void createPlaylist();
    void renamePlaylist();
    void deletePlaylist();
    void removeSelectedTracks();
    bool canEditPlaylists() const;
    void updatePlaylistActions();
    void playlistContentsChanged();
    bool playlistDialogOpen = false;
    void refreshPlaylists(int selected = 0);
    void importMusic();
    void initializeStorage();
    void conserveExisting();
    void copyIntoLibrary(const juce::Array<juce::File>& files, int playlistIndex, bool migrate);
    void remapStoredPath(const juce::String& oldPath, const juce::String& newPath);
    void fillDiscoveryMetadata();
    void searchDiscovery(const juce::String& artist, const juce::String& genre, bool otherArtists);
    void loadTrack(int row, Deck& deck, DeckPanel& panel, bool startPlaying);
    bool loadPath(const juce::String& path, bool intoA, bool startPlaying);
    bool dominantIsA() const { return mixer.currentCrossfade() <= 0.5f; }
    juce::String referencePath() const;
    void resetQueue();
    void advanceTrack(bool intoA);
    void refreshRecommendations();
    void startAnalysis();
    void loadAnalysisCache();
    void saveAnalysisCache();
    bool isPersonal() const { return audioView.load() == 1; }
    void switchView();
    void usePersonalList();
    void enqueueSelected(bool playNext);
    void loadPersonalState();
    void savePersonalState();
    void writePersonalState();
    juce::File libraryFile() const;
    void saveLibrary();
    void loadLibrary();
    juce::Label title, status, volumeLabel, crossfadeLabel, outputStatus;
    juce::Label storageLocation;
    juce::TextButton openStorage { "Carpeta" }, conserveButton { "Conservar anteriores" };
    std::shared_ptr<ManagedLibrary> mediaLibrary;
    juce::ThreadPool storagePool { 1 };
    std::shared_ptr<std::atomic<bool>> cancelStorage;
    bool storageBusy = false;
    DiscoveryPanel discovery;
    juce::ThreadPool discoveryPool { 1 };
    std::shared_ptr<std::atomic<bool>> cancelDiscovery;
    juce::ComboBox viewSelector, personalOrder, personalSidebar;
    juce::TextButton useListButton { "Escuchar lista" }, enqueueNext { "Reproducir despues" }, enqueueEnd { "Al final de la cola" };
    std::atomic<int> audioView { 1 };
    bool restoringPersonal = true;
    bool personalDirty = false;
    int personalSaveTicks = 0;
    juce::ComboBox playlistSelector;
    juce::ComboBox modeSelector;
    juce::Label modeLabel;
    juce::ToggleButton continuous { "Continuar al terminar" };
    juce::TextButton nextButton { "Siguiente" }, analyseButton { "Analizar lista" };
    RecommendationPanel recommendations;
    juce::TextEditor playlistName;
    juce::TextButton createButton { "Crear lista" };
    juce::TextButton renameButton { "Renombrar lista" }, deleteListButton { "Eliminar lista" }, removeTracksButton { "Quitar canciones" };
    juce::TextButton importButton { "Agregar musica" };
    juce::Slider volume, crossfade;
    juce::ListBox trackList;
    std::vector<Playlist> playlists;
    PlaybackQueue playbackQueue;
    AnalysisMap analyses;
    juce::String loadedA, loadedB, analysisProgress;
    bool armedA = false, armedB = false;
    int analysisGeneration = 0;
    juce::ThreadPool analysisPool { 1 };
    std::shared_ptr<std::atomic<bool>> cancelAnalysis;
    // Se declaran antes del mezclador: deben vivir hasta que este se destruya.
    Deck deckA, deckB;
    DJMixer mixer { deckA, deckB };
    DJTransitions transitions { deckA, deckB, mixer };
    DeckPanel panelA { deckA, "A" }, panelB { deckB, "B" };
    PersonalPlayer personal;
    PersonalControls personalControls { personal };
    EditableQueuePanel editableQueue { personal.queue };
    std::unique_ptr<juce::FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

#include "MainComponent.h"

BeatGrid MainComponent::gridFor(const juce::String& path) const
{
    const auto found=analyses.find(path);
    return found!=analyses.end() && found->second.matches(juce::File(path)) ? BeatGrid::from(found->second) : BeatGrid{};
}
void MainComponent::initializeTransitions()
{
    transitionsViewport.setViewedComponent(&transitionsPanel,false);transitionsViewport.setScrollBarsShown(true,false);transitionsViewport.setScrollBarThickness(12);
    transitionsPanel.restore(juce::JSON::parse(libraryFile().getSiblingFile("transitions.json").loadFileAsString()));
    transitionsPanel.onSettings=[this] {transitionSettingsDirty=true;transitionSaveTicks=0;};
    transitionsPanel.onAnalyse=[this] {analyseLoadedDecks();};
    transitionsPanel.onGrid=[this](bool a,double bpm,double offset,bool mark) {editBeatGrid(a,bpm,offset,mark);};
    transitionsPanel.onAction=[this](bool toB,bool fade) {requestDJAction(toB,fade);};
    transitionsPanel.onCancel=[this] {cancelDJTransition();transitionsPanel.setStatus("Transicion cancelada. El crossfader conserva su posicion.");};
    transitionsPanel.onNormal=[this] {
        if(deckA.isPlaying()||deckB.isPlaying()) {transitionsPanel.setStatus("Pausa A y B antes de restablecer la velocidad.");return;}
        transitions.cancel();deckA.setSpeed(1);deckB.setSpeed(1);transitionsPanel.setStatus("A y B: velocidad original, tono original.");
    };
}
void MainComponent::saveTransitionSettings()
{
    if(!transitionSettingsDirty)return;
    const auto file=libraryFile().getSiblingFile("transitions.json");
    if(file.getParentDirectory().createDirectory().wasOk()&&file.replaceWithText(juce::JSON::toString(transitionsPanel.settings())))transitionSettingsDirty=false;
    else status.setText("No se pudieron guardar los ajustes de transicion.",juce::dontSendNotification);
    transitionSaveTicks=0;
}
void MainComponent::cancelDJTransition()
{
    transitions.cancel();
    if(deckA.isScheduled())deckA.pause();if(deckB.isScheduled())deckB.pause();
    wasAutomating=false;
    crossfade.setValue(mixer.currentCrossfade(),juce::dontSendNotification);
}
void MainComponent::requestDJAction(bool toB,bool fade)
{
    if(isPersonal())return;
    const auto master=gridFor(toB ? loadedA : loadedB),target=gridFor(toB ? loadedB : loadedA);
    double seconds=transitionsPanel.seconds();
    if(fade && transitionsPanel.beatCount()>0) {
        if(!master.usable()) {transitionsPanel.setStatus("Para contar golpes, analiza o corrige el BPM del origen.");return;}
        seconds=transitionsPanel.beatCount()*60.0/(master.bpm*(toB ? deckA.speed() : deckB.speed()));
    }
    const auto result=transitions.request(toB,fade,!fade||transitionsPanel.align(),seconds,transitionsPanel.curve(),master,target);
    if(result.failed()) {transitionsPanel.setStatus(result.getErrorMessage());return;}
    if(fade)(toB ? armedA : armedB)=false;
    (toB ? armedB : armedA)=true;
    playbackQueue.markSelected(toB ? loadedB : loadedA);
    transitionsPanel.setStatus("Preparando entrada...");
}
void MainComponent::editBeatGrid(bool intoA,double bpm,double offset,bool mark)
{
    const auto& path=intoA ? loadedA : loadedB;auto& deck=intoA ? deckA : deckB;
    if(path.isEmpty()||!deck.isLoaded()) {transitionsPanel.setStatus("Carga primero una cancion en ese plato.");return;}
    if(mark)offset=deck.position();
    if(!std::isfinite(bpm)||bpm<40||bpm>240||!std::isfinite(offset)||offset<0||offset>=deck.duration()) {
        transitionsPanel.setStatus("BPM: 40-240. Golpe: segundos dentro de la cancion.");return;
    }
    if(cancelBeatAnalysis)cancelBeatAnalysis->store(true);++beatAnalysisGeneration;
    const juce::File file(path);auto& data=analyses[path];data.valid=true;data.bpm=bpm;data.confidence=1;data.beatOffset=offset;data.beatConfidence=1;
    data.gridAnalysed=data.gridValid=data.gridManual=true;data.duration=deck.duration();data.bytes=file.getSize();data.modified=file.getLastModificationTime().toMilliseconds();
    saveAnalysisCache();refreshRecommendations();transitionsPanel.setStatus("Pulso manual guardado. Solo se aplicara al solicitar Sync o una entrada alineada.");
}
void MainComponent::analyseLoadedDecks()
{
    juce::StringArray paths;for(const auto& path : {loadedA,loadedB})if(path.isNotEmpty())paths.addIfNotAlreadyThere(path);
    if(paths.isEmpty()) {transitionsPanel.setStatus("Carga canciones en A y B antes de analizar.");return;}
    if(cancelBeatAnalysis)cancelBeatAnalysis->store(true);
    cancelBeatAnalysis=std::make_shared<std::atomic<bool>>(false);const auto cancelled=cancelBeatAnalysis;const int generation=++beatAnalysisGeneration;
    transitionsPanel.setStatus("Analizando tempo y golpes de los platos cargados...");
    juce::Component::SafePointer<MainComponent> safe(this);
    beatAnalysisPool.addJob([safe,paths,cancelled,generation] {
        for(const auto& path : paths) {
            const auto result=MusicAnalysis::analyse(juce::File(path),[cancelled] {return cancelled->load();});
            if(cancelled->load())return;
            juce::MessageManager::callAsync([safe,path,result,generation] {
                if(!safe||generation!=safe->beatAnalysisGeneration||!result.matches(juce::File(path)))return;
                safe->analyses[path]=result;safe->saveAnalysisCache();safe->refreshRecommendations();
                safe->transitionsPanel.setStatus(result.gridValid ? "Pulso estimado disponible. Compruebalo al escuchar; puedes corregir BPM y golpe."
                    : "Pulso poco claro. Ingresa BPM y un golpe de referencia para usar Sync.");
            });
        }
    });
}
void MainComponent::refreshTransitions()
{
    const auto info=[this](const juce::String& path)->const TrackAnalysis* {
        const auto found=analyses.find(path);return found!=analyses.end()&&found->second.matches(juce::File(path)) ? &found->second : nullptr;
    };
    transitionsPanel.updateDeck(true,loadedA,info(loadedA),deckA);transitionsPanel.updateDeck(false,loadedB,info(loadedB),deckB);
    const auto state=transitions.state();
    const bool active=mixer.transitionActive();
    if(active||wasAutomating)crossfade.setValue(mixer.currentCrossfade(),juce::dontSendNotification);
    wasAutomating=active;
    if(active)transitionsPanel.setStatus(mixer.transitionWaiting() ? "Esperando el siguiente pulso del origen..."
        : "Fundido: "+juce::String(mixer.transitionProgress()*100,1)+" %");
    else if(state!=lastDJState) {
        if(state==DJTransitions::synced)transitionsPanel.setStatus("Entrada al siguiente pulso; tempo alineado. Ambos siguen reproduciendose.");
        if(state==DJTransitions::completed)transitionsPanel.setStatus("Transicion completada. Plato saliente en pausa.");
        if(state==DJTransitions::rejected)transitionsPanel.setStatus("Se cancelo la entrada porque cambiaron la carga, el pulso o la reproduccion. Revisa y vuelve a intentar.");
    }
    lastDJState=state;
    const int completed=transitions.consumeCompletedDeck();
    if(completed!=0) {auto& old=completed==1 ? deckA : deckB;old.pause();(completed==1 ? armedA : armedB)=false;}
}

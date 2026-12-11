#include "MainComponent.h"

juce::File MainComponent::recordingsFolder() const
{
    const auto data = juce::SystemStats::getEnvironmentVariable("DJMUSIC_DATA_DIR", {});
    if (juce::File::isAbsolutePath(data)) return juce::File(data).getChildFile("Recordings");
    return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("DJ Music").getChildFile("Grabaciones");
}

void MainComponent::bindSpatial()
{
    const int target = spatialTarget.getSelectedId();
    spatialPanel.bind(target == 3 ? mixer.spatialB : target == 2 ? mixer.spatialA : personal.spatial);
}
void MainComponent::saveSpatial()
{
    if (!spatialDirty) return;
    auto* root = new juce::DynamicObject();
    root->setProperty("personal", personal.spatial.state());
    root->setProperty("a", mixer.spatialA.state()); root->setProperty("b", mixer.spatialB.state());
    const auto file = libraryFile().getSiblingFile("spatial.json");
    if (file.getParentDirectory().createDirectory().wasOk() && file.replaceWithText(juce::JSON::toString(juce::var(root))))
        spatialDirty = false;
    else status.setText("No se pudieron guardar los ajustes espaciales.", juce::dontSendNotification);
    spatialSaveTicks = 0;
}
void MainComponent::initializeRecording()
{
    spatialViewport.setViewedComponent(&spatialPanel, false);
    spatialViewport.setScrollBarsShown(true, false);
    spatialViewport.setScrollBarThickness(12);
    const auto state = juce::JSON::parse(libraryFile().getSiblingFile("spatial.json").loadFileAsString());
    if (const auto* root = state.getDynamicObject()) {
        personal.spatial.restore(root->getProperty("personal"));
        mixer.spatialA.restore(root->getProperty("a")); mixer.spatialB.restore(root->getProperty("b"));
    }
    spatialTarget.onChange = [this] { bindSpatial(); };
    spatialPanel.onChange = [this] { spatialDirty = true; spatialSaveTicks = 0; };
    recordingStatus.setText("Listo | WAV 24 bits | proteccion de picos", juce::dontSendNotification);
    recordButton.setTooltip("Graba lo que escuchas en ambos modos: musica, mezcla, EQ, espacial y volumen. No usa microfono.");
    recordingsButton.setTooltip(recordingsFolder().getFullPathName());
    exportButton.setEnabled(false); finishButton.setEnabled(false);
    recordButton.onClick = [this] {
        if (exporting || recorder.isRecording()) return;
        const auto name = "Mix-" + juce::Time::getCurrentTime().formatted("%Y-%m-%d_%H-%M-%S") + ".wav";
        const auto file = recordingsFolder().getNonexistentChildFile(name.dropLastCharacters(4), ".wav");
        const auto result = recorder.start(file, deviceRate.load());
        if (result.failed()) { recordingStatus.setText(result.getErrorMessage(), juce::dontSendNotification); return; }
        recordButton.setEnabled(false); finishButton.setEnabled(true); exportButton.setEnabled(false);
        recordingStatus.setTooltip("Guardando en: " + file.getFullPathName());
    };
    finishButton.onClick = [this] { finishRecording(); };
    exportButton.onClick = [this] { exportRecording(); };
    recordingsButton.onClick = [this] {
        const auto folder = recordingsFolder();
        if (folder.createDirectory().wasOk()) folder.revealToUser();
        else recordingStatus.setText("No se pudo abrir la carpeta de tomas.", juce::dontSendNotification);
    };
}

void MainComponent::finishRecording()
{
    const auto result = recorder.stop();
    recordButton.setEnabled(!exporting); finishButton.setEnabled(false); exportButton.setEnabled(recorder.canExport() && !exporting);
    recordingStatus.setText(result.wasOk() ? "Guardado: " + recorder.lastFile().getFileName() : result.getErrorMessage(), juce::dontSendNotification);
    recordingStatus.setTooltip((result.failed() ? result.getErrorMessage() + "\n" : juce::String()) + recorder.lastFile().getFullPathName());
}

void MainComponent::exportRecording()
{
    if (chooser || exporting || !recorder.canExport()) return;
    const auto source = recorder.lastFile();
    chooser = std::make_unique<juce::FileChooser>("Exportar: escribe .wav o .flac (elige un nombre nuevo)",
        source.getSiblingFile(source.getFileNameWithoutExtension() + "-export.wav"), "*.wav;*.flac");
    juce::Component::SafePointer<MainComponent> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [safe, source](const juce::FileChooser& dialog) {
            if (!safe) return;
            const auto target = dialog.getResult(); safe->chooser.reset();
            if (target == juce::File()) return;
            safe->exporting = true; safe->recordButton.setEnabled(false); safe->exportButton.setEnabled(false);
            safe->recordingStatus.setText("Exportando...", juce::dontSendNotification);
            safe->exportPool.addJob([safe, source, target] {
                const auto result = AudioRecorder::exportFile(source, target);
                juce::MessageManager::callAsync([safe, target, result] {
                    if (!safe) return;
                    safe->exporting = false; safe->recordButton.setEnabled(true); safe->exportButton.setEnabled(safe->recorder.canExport());
                    safe->recordingStatus.setText(result.wasOk() ? "Exportado: " + target.getFileName() : result.getErrorMessage(), juce::dontSendNotification);
                    safe->recordingStatus.setTooltip(result.wasOk() ? target.getFullPathName() : result.getErrorMessage());
                });
            });
        });
}

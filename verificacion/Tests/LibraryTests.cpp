#include "ManagedLibrary.h"
#include "MusicDiscovery.h"
#include "Deck.h"
#include "PersonalPlayer.h"
#include <iostream>
#include <stdexcept>

int runLibraryTests(const juce::File& folder)
{
    int checks = 0;
    const auto expect = [&](bool condition, const char* description) {
        if (!condition) throw std::runtime_error(description);
        ++checks;
        std::cout << "OK: " << description << std::endl;
    };
    const auto fixture = [](const juce::File& file, float level) {
        file.getParentDirectory().createDirectory();
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
            .withSampleRate(48000.0).withNumChannels(2).withBitsPerSample(16)
            .withMetadata("INAM", "USB Song").withMetadata("IART", "Test Artist").withMetadata("IGNR", "electronic"));
        if (!writer) throw std::runtime_error("No se pudo crear fixture de biblioteca");
        juce::AudioBuffer<float> buffer(2, 24000);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < buffer.getNumSamples(); ++i) buffer.setSample(c, i, level);
        if (!writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples())) throw std::runtime_error("No se pudo escribir fixture");
    };
    const auto first = folder.getChildFile("usb-a/song.wav"), second = folder.getChildFile("usb-b/song.wav");
    fixture(first, 0.1f); fixture(second, 0.2f);
    const auto root = folder.getChildFile("managed-music");
    ManagedLibrary library(root);
    const auto initial = library.importFile(first);
    expect(initial.succeeded() && initial.file.getParentDirectory() == root && initial.file != first,
           "Importar crea una copia propia en la carpeta de biblioteca");
    expect(first.existsAsFile(), "La importacion conserva el archivo de origen");
    const auto initialHash = juce::SHA256(initial.file).toHexString();
    const auto collision = library.importFile(second);
    expect(collision.succeeded() && collision.file != initial.file && juce::SHA256(initial.file).toHexString() == initialHash,
           "Dos canciones distintas con el mismo nombre no se sobrescriben");
    const auto duplicate = folder.getChildFile("duplicate.wav");
    first.copyFileTo(duplicate);
    const auto reused = library.importFile(duplicate);
    expect(reused.succeeded() && reused.reused && reused.file == initial.file,
           "El mismo contenido con otro nombre reutiliza la copia existente");
    ManagedLibrary reopened(root);
    const auto afterRestart = reopened.importFile(duplicate);
    expect(afterRestart.succeeded() && afterRestart.reused && afterRestart.file == initial.file,
           "El indice de duplicados se recupera al abrir otra vez");
    const auto metadata = MusicDiscovery::readMetadata(initial.file);
    expect(metadata.title == "USB Song" && metadata.artist == "Test Artist", "La copia conserva las etiquetas de titulo y artista");
    const auto references = library.relativeReferences({ initial.file.getFullPathName() });
    const auto secondDeviceRoot = folder.getChildFile("another-device/Media");
    secondDeviceRoot.createDirectory();
    initial.file.copyFileTo(secondDeviceRoot.getChildFile(initial.file.getFileName()));
    ManagedLibrary anotherDevice(secondDeviceRoot);
    expect(anotherDevice.resolveReference(initial.file.getFullPathName(), references)
        == secondDeviceRoot.getChildFile(initial.file.getFileName()).getFullPathName(),
        "Las referencias de biblioteca se adaptan a la carpeta de otro dispositivo");
    PersonalPlayer personal;
    personal.prepareToPlay(512, 48000.0);
    personal.loadPaused(first.getFullPathName());
    personal.queue.add(first.getFullPathName(), false);
    personal.setRepeatPaths({ first.getFullPathName() });
    personal.replacePath(first.getFullPathName(), initial.file.getFullPathName());
    expect(personal.currentPath() == initial.file.getFullPathName()
        && personal.queue.entries()[0].path == initial.file.getFullPathName()
        && personal.getRepeatPaths()[0] == initial.file.getFullPathName(),
        "Conservar una cancion actualiza el reproductor, la cola y la lista de repeticion");
    personal.releaseResources();
    expect(first.deleteFile(), "Se puede retirar el origen de prueba despues de copiar");
    expect(!library.importFile(first).succeeded(), "Un origen desconectado informa el problema sin inventar una copia");
    Deck deck;
    deck.prepareToPlay(512, 48000.0);
    expect(deck.load(initial.file).wasOk() && deck.play(), "La copia se abre aunque el archivo de origen ya no exista");
    juce::AudioBuffer<float> output(2, 512);
    deck.getNextAudioBlock({ &output, 0, 512 });
    deck.getNextAudioBlock({ &output, 0, 512 });
    expect(output.getMagnitude(0, 512) > 0.01f, "La biblioteca propia reproduce audio sin depender del origen");
    for (int i = 0; i < 55; ++i) deck.getNextAudioBlock({ &output, 0, 512 });
    deck.releaseResources();
    const auto invalid = folder.getChildFile("not-audio.wav");
    invalid.replaceWithText("not audio");
    expect(!library.importFile(invalid).succeeded() && invalid.existsAsFile(), "Un archivo invalido no se importa ni se elimina");
    expect(!library.importFile(second, [] { return true; }).succeeded(), "La importacion puede cancelarse antes de copiar");
    const auto cancellationRoot = folder.getChildFile("cancelled-media");
    ManagedLibrary cancelled(cancellationRoot);
    const auto cancelledResult = cancelled.importFile(second, [&] {
        return !cancellationRoot.findChildFiles(juce::File::findFiles, false, ".import-*.part").isEmpty();
    });
    expect(!cancelledResult.succeeded() && cancellationRoot.findChildFiles(juce::File::findFiles, false, "*.part").isEmpty(),
           "Cancelar durante una copia limpia el archivo temporal incompleto");
    const auto blockedRoot = folder.getChildFile("root-is-a-file");
    blockedRoot.replaceWithText("not a directory");
    ManagedLibrary blocked(blockedRoot);
    expect(!blocked.importFile(second).succeeded(), "Un destino que no se puede crear produce un error controlado");
    expect(library.importFile(initial.file).reused, "Volver a importar desde la biblioteca no crea otra copia");

    const auto json = juce::JSON::parse(R"json({"recordings":[
        {"id":"026fa041-3917-4c73-9079-ed16e36f20f8","title":"Known Song (Live)","artist-credit":[{"artist":{"name":"Artist"}}]},
        {"id":"126fa041-3917-4c73-9079-ed16e36f20f8","title":"New Song","artist-credit":[{"artist":{"name":"Artist"}}]},
        {"id":"226fa041-3917-4c73-9079-ed16e36f20f8","title":"New Song (Remaster)","artist-credit":[{"name":"Artist"}]},
        {"id":"javascript:bad","title":"Invalid Id","artist-credit":[{"artist":{"name":"Artist"}}]},
        {"id":"326fa041-3917-4c73-9079-ed16e36f20f8","title":"Artist Interview","artist-credit":[{"artist":{"name":"Artist"}}]},
        {"id":"426fa041-3917-4c73-9079-ed16e36f20f8","title":"Other Song (Remix)","artist-credit":[{"artist":{"name":"Artist"}}]},
        {"id":"526fa041-3917-4c73-9079-ed16e36f20f8","title":"Compilation","artist-credit":[{"artist":{"name":"Various Artists"}}]}
    ]})json");
    const auto songs = MusicDiscovery::parseRecordings(json, { { "Known Song", "Artist", "rock" } }, "Mismo artista");
    expect(songs.size() == 1 && songs.front().title == "New Song", "Las sugerencias excluyen canciones ya importadas, versiones y duplicados");
    expect(songs.front().artist == "Artist" && MusicDiscovery::validId(songs.front().recordingId),
           "Las sugerencias conservan artista y un identificador de catalogo valido");
    expect(!MusicDiscovery::validId("https://example.com") && MusicDiscovery::quoted("A\" OR other:value").contains("\\\""),
           "Las consultas escapan texto y no aceptan enlaces arbitrarios como identificador");
    expect(MusicDiscovery::parseRecordings(juce::var(), {}, {}).empty(), "Una respuesta de catalogo vacia no crea resultados ficticios");
    expect(!MusicDiscovery::search({}, {}, false, {}).error.isEmpty(), "Buscar sin artista devuelve una indicacion sin consultar internet");
    expect(!MusicDiscovery::search("Artist", "", true, {}).error.isEmpty(), "Buscar otros artistas sin genero pide un genero");
    expect(!MusicDiscovery::search("Artist", {}, false, {}, [] { return true; }).error.isEmpty(), "Una busqueda externa se puede cancelar");
    return checks;
}

#include "PersonalPlayer.h"
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <thread>

int runPersonalTests(const juce::File& folder)
{
    int checks = 0;
    const auto expect = [&](bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
        ++checks;
        std::cout << "OK: " << message << std::endl;
    };
    const auto pathA = folder.getChildFile("personal-a.wav");
    const auto pathB = folder.getChildFile("personal-b.wav");
    const auto pathC = folder.getChildFile("personal-c.wav");
    const auto fixture = [](const juce::File& file, float level) {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
            .withSampleRate(48000.0).withNumChannels(2).withBitsPerSample(16));
        if (!writer) throw std::runtime_error("No se pudo crear audio personal de prueba");
        juce::AudioBuffer<float> buffer(2, 57600);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < buffer.getNumSamples(); ++i) buffer.setSample(c, i, level);
        if (!writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples())) throw std::runtime_error("Fallo al escribir audio");
    };
    fixture(pathA, 0.1f); fixture(pathB, 0.3f); fixture(pathC, 0.2f);
    const auto a = pathA.getFullPathName(), b = pathB.getFullPathName(), c = pathC.getFullPathName();
    // JUCE completa una pausa/parada desde el callback del dispositivo. Durante
    // estas operaciones simulamos ese callback, sin emitir sonido ni tocar la UI.
    const auto audioControl = [](PersonalPlayer& target, const std::function<void()>& action) {
        std::atomic<bool> done { false };
        std::thread callback([&] {
            juce::AudioBuffer<float> block(2, 512);
            while (!done.load()) { target.getNextAudioBlock({ &block, 0, 512 }); juce::Thread::sleep(1); }
        });
        action();
        done.store(true);
        callback.join();
    };
    ListeningQueue queue;
    queue.replace({ a, b, c }, PlaybackQueue::manual, {}, {});
    expect(queue.size() == 3 && queue.entries()[0].path == a, "La cola personal conserva el orden de lista cuando se solicita");
    queue.add(c, true);
    queue.add(a, false);
    expect(queue.entries().front().path == c && queue.entries().back().path == a,
           "Reproducir despues y agregar al final respetan la posicion solicitada");
    queue.reorderAutomatic(PlaybackQueue::random, {}, {});
    expect(queue.entries().front().path == c && queue.entries().back().path == a,
           "La mezcla automatica respeta despues y al final de las selecciones manuales");
    queue.move(0, queue.size() - 1);
    const auto ordered = queue.toJson();
    queue.reorderAutomatic(PlaybackQueue::random, {}, {});
    expect(juce::JSON::toString(ordered) == juce::JSON::toString(queue.toJson()),
           "El orden hecho a mano no vuelve a barajarse");
    ListeningQueue restored;
    restored.restore(juce::JSON::parse(juce::JSON::toString(queue.toJson())));
    expect(juce::JSON::toString(restored.toJson()) == juce::JSON::toString(queue.toJson()),
           "La cola sobrevive a una conversion JSON y recupera las elecciones manuales");
    const int before = restored.size();
    expect(restored.remove(0) && restored.size() == before - 1 && pathA.existsAsFile() && pathB.existsAsFile(),
           "Quitar de la cola no borra los archivos musicales");
    expect(!restored.move(-1, 0) && !restored.remove(999), "Las posiciones invalidas de cola no provocan cambios");
    ListeningQueue listOrder;
    listOrder.replace({ c, a, b }, PlaybackQueue::manual, {}, {});
    listOrder.reorderAutomatic(PlaybackQueue::manual, {}, {}, { a, b, c });
    expect(listOrder.entries()[0].path == a && listOrder.entries()[2].path == c,
           "En orden recupera el orden de la lista para las entradas automaticas");

    PersonalPlayer player;
    player.setFadeSeconds(0.4);
    player.prepareToPlay(512, 48000.0);
    player.queue.replace({ a, b, c }, PlaybackQueue::manual, {}, {});
    expect(player.play() && player.currentPath() == a, "Reproducir inicia la primera cancion de la cola personal");
    juce::AudioBuffer<float> output(2, 512);
    const auto render = [&] {
        player.getNextAudioBlock({ &output, 0, 512 });
        player.tick();
        juce::Thread::sleep(1);
    };
    bool overlapped = false, mixedAudio = false;
    for (int i = 0; i < 130; ++i)
    {
        render();
        if (player.isTransitioning())
        {
            overlapped = true;
            const float value = output.getSample(0, 511);
            mixedAudio = mixedAudio || (value > 0.09f && value < 0.19f);
        }
    }
    expect(overlapped && mixedAudio, "El fundido superpone realmente las dos canciones");
    expect(player.currentPath() == b, "Al completar el fundido la siguiente cancion pasa a ser la actual");
    expect(player.queue.size() == 1, "La cola consume cada cancion una sola vez durante el fundido");
    const int beforePause = player.queue.size();
    audioControl(player, [&] { player.pause(); });
    // Sin dispositivo real, entregamos el último bloque pendiente de la rampa de parada.
    render();
    const double paused = player.position();
    for (int i = 0; i < 8; ++i) render();
    expect(!player.isPlaying() && std::abs(player.position() - paused) < 0.001 && player.queue.size() == beforePause,
           "Pausar detiene la posicion sin consumir otra cancion");
    player.play();
    for (int i = 0; i < 8; ++i) render();
    expect(player.position() > paused, "El reproductor personal puede continuar tras una pausa");
    audioControl(player, [&] { player.stop(); });
    expect(!player.isPlaying() && player.position() == 0.0, "Detener vuelve al inicio y cancela la continuacion");
    const auto stoppedPath = player.currentPath();
    for (int i = 0; i < 180; ++i) render();
    expect(player.currentPath() == stoppedPath && !player.isPlaying(), "El temporizador no reinicia la musica despues de detener");
    expect(!player.playNow(folder.getChildFile("ausente-personal.wav").getFullPathName())
        && player.currentPath() == stoppedPath, "Una carga personal ausente conserva la cancion anterior");
    player.releaseResources();

    PersonalPlayer reserved;
    reserved.prepareToPlay(512, 48000.0);
    reserved.setFadeSeconds(12.0);
    reserved.queue.replace({ a, b }, PlaybackQueue::manual, {}, {});
    reserved.play();
    for (int i = 0; i < 20; ++i)
    {
        reserved.getNextAudioBlock({ &output, 0, 512 }); reserved.tick(); juce::Thread::sleep(1);
    }
    expect(!reserved.isTransitioning() && reserved.currentPath() == a,
           "Un fundido largo no corta el principio de una cancion corta");
    expect(reserved.queueForPersistence().getArray() && reserved.queueForPersistence().getArray()->size() == 1,
           "Guardar durante la preparacion conserva la cancion reservada");
    reserved.enqueue(c, true);
    expect(reserved.incomingPath().isEmpty() && reserved.queue.entries()[0].path == c && reserved.queue.size() == 2,
           "Reproducir despues sustituye una precarga que aun no empezo sin perderla");
    reserved.queue.remove(0);
    audioControl(reserved, [&] { reserved.stop(); });
    expect(reserved.queue.size() == 1 && reserved.queue.entries()[0].path == b,
           "Detener devuelve la cancion preparada a la cola");
    reserved.setFadeSeconds(0.0);
    reserved.play();
    bool anyFade = false;
    for (int i = 0; i < 130; ++i)
    {
        reserved.getNextAudioBlock({ &output, 0, 512 }); reserved.tick();
        anyFade = anyFade || reserved.isTransitioning(); juce::Thread::sleep(1);
    }
    expect(!anyFade && reserved.currentPath() == b, "Cero segundos cambia de cancion sin superposicion");
    audioControl(reserved, [&] { reserved.stop(); });
    reserved.releaseResources();

    PersonalPlayer missing;
    missing.prepareToPlay(512, 48000.0);
    missing.queue.add(folder.getChildFile("missing.wav").getFullPathName(), false);
    missing.queue.add(c, false);
    expect(missing.play() && missing.currentPath() == c, "La cola omite archivos ausentes y continua con el siguiente valido");
    audioControl(missing, [&] { missing.stop(); });
    missing.releaseResources();
    PersonalPlayer repeating;
    repeating.prepareToPlay(512, 48000.0);
    expect(!repeating.play(), "Una cola personal vacia no inicia audio");
    repeating.setFadeSeconds(0.0);
    repeating.setRepeatPaths({ c });
    repeating.setRepeat(true);
    repeating.queue.add(c, false);
    repeating.play();
    for (int i = 0; i < 145; ++i)
    {
        repeating.getNextAudioBlock({ &output, 0, 512 }); repeating.tick(); juce::Thread::sleep(1);
    }
    expect(repeating.isPlaying() && repeating.currentPath() == c && repeating.position() < 0.5,
           "Repetir lista comienza otra vuelta cuando termina la cola");
    audioControl(repeating, [&] { repeating.stop(); });
    repeating.releaseResources();
    return checks;
}

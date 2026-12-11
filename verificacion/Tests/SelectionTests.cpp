#include "PlaybackQueue.h"
#include "Deck.h"
#include <iostream>
#include <stdexcept>
#include <set>
#include <cmath>

int runSelectionTests(const juce::File& folder)
{
    int checks = 0;
    const auto expect = [&](bool condition, const char* description) {
        if (!condition) throw std::runtime_error(description);
        ++checks;
        std::cout << "OK: " << description << std::endl;
    };
    PlaybackQueue queue(12345);
    const juce::StringArray paths { "first", "near", "far", "unknown", "near" };
    queue.reset(paths);
    expect(queue.remainingCount() == 4, "La cola elimina rutas duplicadas");
    const auto firstPreview = queue.preview(PlaybackQueue::random, {}, {});
    expect(firstPreview == queue.preview(PlaybackQueue::random, {}, {}), "Ver la cola no cambia el orden aleatorio");
    std::set<juce::String> selected;
    for (int i = 0; i < 4; ++i)
    {
        const auto order = queue.preview(PlaybackQueue::random, {}, {});
        expect(!order.empty() && selected.insert(order.front()).second, "La seleccion aleatoria no repite dentro de la vuelta");
        queue.markSelected(order.front());
    }
    expect(queue.remainingCount() == 0, "La vuelta termina tras recorrer todos los archivos");
    queue.reset({});
    expect(queue.preview(PlaybackQueue::intelligent, {}, {}).empty(), "Una lista vacia no inventa selecciones");
    queue.reset({ "single" });
    queue.markSelected("single");
    expect(queue.remainingCount() == 0, "Una lista de una cancion se consume correctamente");

    AnalysisMap known;
    TrackAnalysis reference;
    reference.valid = true;
    reference.bpm = 120.0;
    reference.rmsDb = -16.0;
    known["first"] = reference;
    auto near = reference;
    near.bpm = 121.0;
    near.rmsDb = -15.0;
    known["near"] = near;
    auto far = reference;
    far.bpm = 165.0;
    far.rmsDb = -6.0;
    known["far"] = far;
    const auto ranking = PlaybackQueue::recommend(paths, "first", known);
    expect(ranking.size() == 2 && ranking.front().path == "near", "Las recomendaciones priorizan ritmo y nivel cercanos sin duplicados");
    expect(PlaybackQueue::recommend(paths, "unknown", known).empty(), "Sin analisis de referencia no se inventa compatibilidad");
    queue.reset(paths);
    queue.markSelected("first");
    expect(queue.preview(PlaybackQueue::intelligent, "first", known).front() == "near", "El modo inteligente utiliza el ranking real");
    queue.markSelected("near");
    const auto remaining = queue.preview(PlaybackQueue::intelligent, "first", known);
    expect(remaining.size() == 2 && std::find(remaining.begin(), remaining.end(), "near") == remaining.end(),
           "El modo inteligente no vuelve a elegir una cancion consumida");
    expect(queue.preview(PlaybackQueue::intelligent, "none", {})
        == queue.preview(PlaybackQueue::random, "none", {}), "Sin datos, el modo inteligente usa orden aleatorio");

    const auto writeFixture = [&](const juce::String& name, double rate, double bpm, double seconds, bool silence) {
        const auto file = folder.getChildFile(name);
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
            .withSampleRate(rate).withNumChannels(2).withBitsPerSample(16));
        if (!writer) throw std::runtime_error("No se pudo escribir fixture de seleccion");
        juce::AudioBuffer<float> audio(2, static_cast<int>(rate * seconds));
        for (int i = 0; i < audio.getNumSamples(); ++i)
        {
            const double beatPosition = bpm > 0 ? std::fmod(i / rate, 60.0 / bpm) : 0.0;
            const float value = silence ? 0.0f : bpm == 0 ? 0.1f
                : beatPosition < 0.04 ? static_cast<float>(0.7 * std::exp(-beatPosition * 90.0)) : 0.0f;
            audio.setSample(0, i, value);
            audio.setSample(1, i, value);
        }
        if (!writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples()))
            throw std::runtime_error("No se pudo escribir fixture");
        return file;
    };
    const auto pulse120 = writeFixture("pulso-120.wav", 44100.0, 120.0, 12.0, false);
    const auto pulse90 = writeFixture("pulso-90.wav", 48000.0, 90.0, 12.0, false);
    const auto analysed120 = MusicAnalysis::analyse(pulse120);
    const auto analysed90 = MusicAnalysis::analyse(pulse90);
    expect(analysed120.valid && std::abs(analysed120.bpm - 120.0) < 3.0, "Se estima un pulso de 120 BPM en un WAV de 44.1 kHz");
    expect(analysed90.valid && std::abs(analysed90.bpm - 90.0) < 3.0, "Se estima un pulso de 90 BPM en un WAV de 48 kHz");
    expect(analysed120.rmsDb < 0.0 && analysed120.rmsDb > -70.0 && analysed120.duration > 11.9,
           "El analisis mide nivel y duracion del archivo");
    expect(analysed120.matches(pulse120), "El analisis conserva la huella del archivo");
    const auto silence = MusicAnalysis::analyse(writeFixture("silencio.wav", 48000.0, 0.0, 7.0, true));
    expect(silence.valid && silence.bpm == 0.0 && silence.rmsDb <= -70.0, "El silencio no recibe un BPM inventado");
    const auto constant = MusicAnalysis::analyse(writeFixture("constante.wav", 44100.0, 0.0, 7.0, false));
    expect(constant.valid && constant.bpm == 0.0, "Una señal constante no recibe un ritmo ficticio");
    expect(!MusicAnalysis::analyse(pulse120, [] { return true; }).valid, "Se puede cancelar el analisis");
    expect(!MusicAnalysis::analyse(folder.getChildFile("ausente.wav")).valid, "Se informa un archivo ausente sin detener el analizador");
    pulse120.appendText("changed");
    expect(!analysed120.matches(pulse120), "Modificar un archivo invalida su analisis almacenado");

    const auto shortFile = writeFixture("final-corto.wav", 48000.0, 0.0, 0.1, false);
    Deck deck;
    deck.prepareToPlay(256, 48000.0);
    expect(deck.load(shortFile).wasOk() && !deck.hasFinished(), "Cargar un archivo no se confunde con su final");
    deck.play();
    juce::AudioBuffer<float> output(2, 256);
    for (int i = 0; i < 40; ++i) deck.getNextAudioBlock({ &output, 0, 256 });
    expect(deck.hasFinished(), "El motor detecta el final natural para la reproduccion continua");
    deck.stop();
    expect(!deck.hasFinished(), "Detener manualmente no se interpreta como final natural");
    deck.releaseResources();
    return checks;
}

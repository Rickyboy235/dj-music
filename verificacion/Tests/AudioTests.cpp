#include "Deck.h"
#include "DJMixer.h"
#include "MusicDiscovery.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
int checks = 0;
void expect(bool condition, const char* description)
{
    if (!condition) throw std::runtime_error(description);
    ++checks;
    std::cout << "OK: " << description << std::endl;
}

// Señal conocida: permite comprobar numéricamente qué salió del mezclador.
class ConstantSource final : public juce::AudioSource
{
public:
    explicit ConstantSource(float value) : level(value) {}
    void prepareToPlay(int, double) override {}
    void releaseResources() override {}
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override
    {
        for (int c = 0; c < info.buffer->getNumChannels(); ++c)
            for (int i = 0; i < info.numSamples; ++i)
                info.buffer->setSample(c, info.startSample + i, level);
    }
private:
    float level;
};

class ToneSource final : public juce::AudioSource
{
public:
    explicit ToneSource(double frequency) : hz(frequency) {}
    void prepareToPlay(int, double sampleRate) override { rate = sampleRate; phase = 0.0; }
    void releaseResources() override {}
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override
    {
        for (int i = 0; i < info.numSamples; ++i)
        {
            const float value = 0.05f * static_cast<float>(std::sin(phase));
            phase += 2.0 * juce::MathConstants<double>::pi * hz / rate;
            if (phase >= 2.0 * juce::MathConstants<double>::pi)
                phase -= 2.0 * juce::MathConstants<double>::pi;
            for (int c = 0; c < info.buffer->getNumChannels(); ++c)
                info.buffer->setSample(c, info.startSample + i, value);
        }
    }
private:
    double hz, rate = 48000.0, phase = 0.0;
};

double measureEq(ThreeBandEQ::Band band, float db, double hz, double rate)
{
    ThreeBandEQ eq;
    eq.setGain(band, db);
    eq.prepare(rate);
    ToneSource tone(hz);
    tone.prepareToPlay(256, rate);
    juce::AudioBuffer<float> buffer(2, 256);
    double inEnergy = 0.0, outEnergy = 0.0;
    for (int block = 0; block < 100; ++block)
    {
        tone.getNextAudioBlock({ &buffer, 0, 256 });
        if (block >= 50)
            for (int i = 0; i < 256; ++i) inEnergy += std::pow(buffer.getSample(0, i), 2);
        eq.process(buffer, 256);
        if (block >= 50)
            for (int i = 0; i < 256; ++i) outEnergy += std::pow(buffer.getSample(0, i), 2);
    }
    return 10.0 * std::log10(outEnergy / inEnergy);
}

void testEqualizer()
{
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        bool neutral = true, boosts = true, cuts = true;
        const double frequencies[] = { 60.0, 1000.0, 12000.0 };
        for (int band = 0; band < 3; ++band)
        {
            const auto selected = static_cast<ThreeBandEQ::Band>(band);
            neutral = neutral && std::abs(measureEq(selected, 0.0f, frequencies[band], rate)) < 0.01;
            boosts = boosts && std::abs(measureEq(selected, 6.0f, frequencies[band], rate) - 6.0) < 0.5;
            cuts = cuts && std::abs(measureEq(selected, -6.0f, frequencies[band], rate) + 6.0) < 0.5;
        }
        expect(neutral, "EQ a cero conserva las tres frecuencias de prueba");
        expect(boosts, "Cada banda refuerza su frecuencia con la ganancia esperada");
        expect(cuts, "Cada banda reduce su frecuencia con la ganancia esperada");
    }
    expect(std::abs(measureEq(ThreeBandEQ::bass, 12.0f, 12000.0, 48000.0)) < 0.1,
           "Los graves no refuerzan los agudos lejanos");
    expect(std::abs(measureEq(ThreeBandEQ::treble, 12.0f, 60.0, 48000.0)) < 0.1,
           "Los agudos no refuerzan los graves lejanos");
    expect(std::abs(measureEq(ThreeBandEQ::mid, 12.0f, 60.0, 48000.0)) < 0.3,
           "Los medios se concentran alrededor de su frecuencia central");

    ThreeBandEQ eq;
    eq.prepare(48000.0);
    juce::AudioBuffer<float> stereo(2, 257);
    bool stable = true, separate = true;
    for (int block = 0; block < 100; ++block)
    {
        for (int band = 0; band < 3; ++band)
            eq.setGain(static_cast<ThreeBandEQ::Band>(band), block % 2 == 0 ? -12.0f : 12.0f);
        stereo.clear();
        for (int i = 0; i < 257; ++i) stereo.setSample(0, i, 0.05f);
        eq.process(stereo, 257);
        for (int i = 0; i < 257; ++i)
        {
            stable = stable && std::isfinite(stereo.getSample(0, i)) && std::abs(stereo.getSample(0, i)) < 1.0f;
            separate = separate && stereo.getSample(1, i) == 0.0f;
        }
    }
    expect(stable, "Mover rapidamente las bandas mantiene estable el audio");
    expect(separate, "Los filtros no mezclan los canales izquierdo y derecho");
    for (int band = 0; band < 3; ++band) eq.setGain(static_cast<ThreeBandEQ::Band>(band), 0.0f);
    for (int block = 0; block < 100; ++block)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 257; ++i) stereo.setSample(c, i, 0.05f);
        eq.process(stereo, 257);
    }
    expect(std::abs(stereo.getSample(0, 256) - 0.05f) < 0.0001f,
           "Restablecer las bandas devuelve la respuesta neutra");

    ToneSource a(60.0), b(60.0);
    DJMixer mixer(a, b);
    mixer.setMasterVolume(1.0f);
    mixer.prepareToPlay(256, 48000.0);
    juce::AudioBuffer<float> output(2, 256);
    const auto level = [&] {
        double energy = 0.0;
        for (int block = 0; block < 200; ++block)
        {
            mixer.getNextAudioBlock({ &output, 0, 256 });
            if (block >= 100)
                for (int i = 0; i < 256; ++i) energy += std::pow(output.getSample(0, i), 2);
        }
        return std::sqrt(energy / 25600.0);
    };
    const double baseline = level();
    mixer.setEqA(ThreeBandEQ::bass, 6.0f);
    expect(level() / baseline > 1.8, "El EQ de A se aplica antes del crossfader");
    mixer.setCrossfade(1.0f);
    expect(std::abs(level() / baseline - 1.0) < 0.03, "Cambiar el EQ de A no afecta B");
    mixer.setEqB(ThreeBandEQ::bass, -6.0f);
    expect(level() / baseline < 0.6, "B tiene su ecualizacion independiente");
    mixer.releaseResources();

    ConstantSource loudA(0.8f), silentB(0.0f);
    DJMixer loud(loudA, silentB);
    loud.setMasterVolume(1.0f);
    loud.setEqA(ThreeBandEQ::bass, 12.0f);
    loud.prepareToPlay(256, 48000.0);
    for (int block = 0; block < 100; ++block) loud.getNextAudioBlock({ &output, 0, 256 });
    expect(loud.consumeOverload(), "Se detecta nivel excesivo al reforzar el EQ");
    expect(!loud.consumeOverload(), "El indicador de sobrecarga se puede restablecer");
    loud.setMasterVolume(0.1f);
    for (int block = 0; block < 100; ++block) loud.getNextAudioBlock({ &output, 0, 256 });
    loud.consumeOverload();
    loud.getNextAudioBlock({ &output, 0, 256 });
    expect(!loud.consumeOverload(), "Bajar volumen corrige el exceso de nivel");
    loud.releaseResources();
}

void testMixer()
{
    ConstantSource a(0.2f), b(0.8f);
    DJMixer mixer(a, b);
    mixer.setMasterVolume(1.0f);
    mixer.prepareToPlay(128, 48000.0);
    juce::AudioBuffer<float> output(2, 2048);
    const auto render = [&] {
        mixer.getNextAudioBlock({ &output, 0, output.getNumSamples() });
        return output.getSample(0, output.getNumSamples() - 1);
    };
    expect(std::abs(render() - 0.2f) < 0.00001f, "Izquierda: solo se escucha A");
    mixer.setCrossfade(1.0f);
    mixer.getNextAudioBlock({ &output, 0, output.getNumSamples() });
    float maxStep = 0.0f;
    for (int i = 1; i < output.getNumSamples(); ++i)
        maxStep = juce::jmax(maxStep, std::abs(output.getSample(0, i) - output.getSample(0, i - 1)));
    expect(maxStep < 0.002f, "El cambio del crossfader se suaviza");
    expect(std::abs(render() - 0.8f) < 0.00001f, "Derecha: solo se escucha B");
    mixer.setCrossfade(0.5f);
    expect(std::abs(render() - 0.5f) < 0.00001f, "Centro: se mezclan A y B");
    mixer.setVolumeA(0.0f);
    expect(std::abs(render() - 0.4f) < 0.00001f, "Volumen de A independiente");
    mixer.setMasterVolume(0.5f);
    expect(std::abs(render() - 0.2f) < 0.00001f, "Volumen general aplicado a la mezcla");
    mixer.setVolumeB(0.0f);
    expect(std::abs(render()) < 0.00001f, "Ambos volumenes a cero producen silencio");

    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < output.getNumSamples(); ++i) output.setSample(c, i, 0.9f);
    mixer.getNextAudioBlock({ &output, 17, 1000 });
    expect(output.getSample(0, 16) == 0.9f && output.getSample(1, 1017) == 0.9f,
           "Se respeta la region activa del buffer");
    mixer.releaseResources();
    mixer.prepareToPlay(256, 44100.0);
    expect(std::isfinite(render()), "El mezclador admite reiniciar el dispositivo");
    mixer.releaseResources();

    ConstantSource fullA(1.0f), fullB(1.0f);
    DJMixer full(fullA, fullB);
    full.setMasterVolume(1.0f);
    full.prepareToPlay(128, 48000.0);
    bool bounded = true;
    for (float x : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 0.0f })
    {
        full.setCrossfade(x);
        full.getNextAudioBlock({ &output, 0, output.getNumSamples() });
        for (int i = 0; i < output.getNumSamples(); ++i)
            bounded = bounded && std::abs(output.getSample(0, i)) <= 1.00001f;
    }
    expect(bounded, "Dos fuentes a nivel maximo no saturan la suma lineal");
    full.releaseResources();
}

juce::File makeTone(const juce::File& folder, const juce::String& name,
                    double rate, int channels)
{
    const auto file = folder.getChildFile(name);
    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    if (!stream) throw std::runtime_error("No se pudo crear el WAV de prueba");
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
        .withSampleRate(rate).withNumChannels(channels).withBitsPerSample(16));
    if (!writer) throw std::runtime_error("No se pudo crear el escritor WAV");
    juce::AudioBuffer<float> samples(channels, static_cast<int>(rate * 3));
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < samples.getNumSamples(); ++i)
            samples.setSample(c, i, 0.25f * std::sin(static_cast<float>(i * 440.0 * 2.0 * juce::MathConstants<double>::pi / rate)));
    if (!writer->writeFromAudioSampleBuffer(samples, 0, samples.getNumSamples()))
        throw std::runtime_error("No se pudo escribir el WAV");
    return file;
}

void testDecks(const juce::File& folder)
{
    const auto first = makeTone(folder, "stereo-44100.wav", 44100.0, 2);
    const auto second = makeTone(folder, "mono-48000.wav", 48000.0, 1);
    Deck a, b;
    expect(!a.play(), "Un reproductor vacio no inicia");
    expect(a.load(first).wasOk() && b.load(second).wasOk(), "Carga de WAV stereo y mono");
    DJMixer mixer(a, b);
    mixer.setCrossfade(0.5f);
    mixer.prepareToPlay(256, 48000.0);
    expect(a.play() && b.play(), "Ambos reproductores pueden iniciar");
    juce::AudioBuffer<float> output(2, 2048);
    mixer.getNextAudioBlock({ &output, 0, 2048 });
    expect(output.getMagnitude(0, 2048) > 0.01f, "Mezcla real de archivos con distintas frecuencias");
    expect(a.position() > 0.0 && b.position() > 0.0, "Las dos canciones avanzan");
    const auto positionB = b.position();
    a.pause();
    mixer.getNextAudioBlock({ &output, 0, 2048 });
    const auto pausedPosition = a.position();
    mixer.getNextAudioBlock({ &output, 0, 2048 });
    expect(std::abs(a.position() - pausedPosition) < 0.0001 && b.position() > positionB,
           "Pausar A conserva su posicion y B continua");
    expect(a.play(), "A puede continuar tras la pausa");
    mixer.getNextAudioBlock({ &output, 0, 2048 });
    a.stop();
    expect(a.position() == 0.0, "Detener devuelve A al inicio");
    expect(a.load(folder.getChildFile("no-existe.wav")).failed() && a.isLoaded(),
           "Un archivo ausente se rechaza y conserva la carga anterior");
    const auto invalid = folder.getChildFile("invalido.wav");
    invalid.replaceWithText("Esto no es audio");
    expect(a.load(invalid).failed() && a.isLoaded(), "Un archivo invalido se rechaza sin perder la carga");
    expect(a.load(second).wasOk() && a.play(), "Se puede reemplazar la cancion cargada");
    mixer.getNextAudioBlock({ &output, 0, 2048 });
    expect(output.getMagnitude(0, 2048) > 0.01f, "La mezcla sigue funcionando tras reemplazar A");
    a.stop();
    b.stop();
    mixer.getNextAudioBlock({ &output, 0, 2048 });
    mixer.getNextAudioBlock({ &output, 0, 2048 });
    expect(output.getMagnitude(0, 2048) < 0.00001f, "Detener ambos reproductores produce silencio");
    mixer.releaseResources();
}
}

int runSelectionTests(const juce::File& folder);
int runPersonalTests(const juce::File& folder);
int runLibraryTests(const juce::File& folder);
int runSpatialRecordingTests(const juce::File& folder);
int runPlaylistTests(const juce::File& folder);
int runEffectsTests(const juce::File& folder);
int runTransitionTests(const juce::File& folder);

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI initialiser;
    try
    {
        if (argc > 1 && juce::String(argv[1]) == "--live-discovery")
        {
            const auto same = MusicDiscovery::search("Daft Punk", {}, false, {});
            std::cout << "Mismo artista: " << same.songs.size() << " | " << same.error << std::endl;
            if (!same.error.isEmpty() || same.songs.empty()) return 1;
            for (const auto& song : same.songs) std::cout << song.artist << " - " << song.title << std::endl;
            const auto genre = MusicDiscovery::search("Daft Punk", "electronic", true, {});
            std::cout << "Otros artistas electronic: " << genre.songs.size() << " | " << genre.error << std::endl;
            if (!genre.error.isEmpty() || genre.songs.empty()) return 1;
            for (const auto& song : genre.songs) std::cout << song.artist << " - " << song.title << std::endl;
            return 0;
        }
        const auto folder = juce::File::getCurrentWorkingDirectory()
            .getChildFile("audio-test-" + juce::Uuid().toString());
        const auto result = folder.createDirectory();
        if (result.failed()) throw std::runtime_error("No se pudo crear la carpeta de pruebas");
        testMixer();
        testEqualizer();
        testDecks(folder);
        checks += runSelectionTests(folder);
        checks += runPersonalTests(folder);
        checks += runLibraryTests(folder);
        checks += runSpatialRecordingTests(folder);
        checks += runPlaylistTests(folder);
        checks += runEffectsTests(folder);
        checks += runTransitionTests(folder);
        std::cout << "PASS: " << checks << " comprobaciones; archivos en "
                  << folder.getFullPathName() << std::endl;
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << std::endl;
        return 1;
    }
}

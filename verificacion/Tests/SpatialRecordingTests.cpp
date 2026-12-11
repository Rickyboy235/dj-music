#include "SpatialProcessor.h"
#include "AudioRecorder.h"
#include <iostream>
#include <stdexcept>
#include <limits>

int runSpatialRecordingTests(const juce::File& folder)
{
    int checks = 0;
    const auto expect = [&](bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
        ++checks; std::cout << "OK: " << message << std::endl;
    };
    const auto fill = [](juce::AudioBuffer<float>& b, double rate, int offset = 0) {
        for (int i = 0; i < b.getNumSamples(); ++i) {
            const float sample = 0.4f * std::sin(static_cast<float>(2 * juce::MathConstants<double>::pi * 440 * (i + offset) / rate));
            b.setSample(0, i, sample); b.setSample(1, i, -sample);
        }
    };
    for (double rate : { 8000.0, 44100.0, 48000.0, 96000.0 })
    {
        SpatialProcessor spatial; spatial.prepare(rate);
        juce::AudioBuffer<float> b(2, 8192); fill(b, rate);
        const auto dry = b;
        spatial.process(b, 7, 8000);
        bool exact = true;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 8192; ++i) exact &= b.getSample(c, i) == dry.getSample(c, i);
        expect(exact, "Espacial desactivado conserva exactamente el estereo y los bordes del bloque");
        spatial.setEnabled(true); spatial.setMix(1); spatial.setPeriod(4);
        spatial.process(b, 0, b.getNumSamples());
        expect(std::isfinite(b.getMagnitude(0, 8192)) && b.getRMSLevel(0, 4096, 4096) > 0.001f,
            "HRTF finito y sin desaparicion de contenido estereo en contrafase, a distintas frecuencias");
    }
    const auto impulse = [](float degrees) {
        SpatialProcessor spatial; spatial.setEnabled(true); spatial.setOrbit(false);
        spatial.setAngle(degrees); spatial.setWidth(20); spatial.setMix(1); spatial.prepare(48000);
        juce::AudioBuffer<float> warm(2, 16000); warm.clear(); spatial.process(warm, 0, 16000);
        juce::AudioBuffer<float> b(2, 512); b.clear(); b.setSample(0, 0, 0.5f); b.setSample(1, 0, 0.5f);
        spatial.process(b, 0, 512); return b;
    };
    const auto right = impulse(90), left = impulse(-90);
    expect(right.getRMSLevel(1, 0, 512) > right.getRMSLevel(0, 0, 512) * 1.3f, "Una fuente a la derecha favorece el oido derecho");
    expect(left.getRMSLevel(0, 0, 512) > left.getRMSLevel(1, 0, 512) * 1.3f, "Una fuente a la izquierda favorece el oido izquierdo");
    float symmetry = 0;
    for (int i = 0; i < 512; ++i) symmetry = juce::jmax(symmetry, std::abs(right.getSample(0,i) - left.getSample(1,i)));
    expect(symmetry < 0.00001f, "Las posiciones opuestas conservan la simetria binaural");
    const auto firstArrival = [](const juce::AudioBuffer<float>& b, int c) {
        for (int i = 0; i < b.getNumSamples(); ++i) if (std::abs(b.getSample(c,i)) > 0.002f) return i;
        return 512;
    };
    expect(firstArrival(right, 1) < firstArrival(right, 0), "La HRTF conserva el retardo fisico entre oidos");

    SpatialProcessor whole, chunks;
    for (auto* s : { &whole, &chunks }) { s->setEnabled(true); s->setReverse(true); s->prepare(48000); }
    juce::AudioBuffer<float> a(2, 23001); fill(a, 48000); auto b = a;
    whole.process(a, 0, a.getNumSamples());
    for (int pos = 0; pos < b.getNumSamples(); pos += 257) chunks.process(b, pos, juce::jmin(257, b.getNumSamples() - pos));
    float error = 0;
    for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) error = juce::jmax(error, std::abs(a.getSample(c,i) - b.getSample(c,i)));
    expect(error < 1e-6f, "El espacial es independiente del tamano de los bloques de audio");
    whole.setMix(std::numeric_limits<float>::quiet_NaN()); whole.setPeriod(0); whole.setWidth(999); whole.setAngle(-999);
    expect(whole.getMix() == 0.8f && whole.getPeriod() == 4 && whole.getWidth() == 120 && whole.getAngle() == -180,
        "Parametros invalidos se reemplazan o limitan de forma segura");
    SpatialProcessor restored; restored.restore(whole.state());
    expect(restored.isEnabled() && restored.getReverse() && restored.getPeriod() == 4 && restored.getWidth() == 120,
        "Los ajustes de experiencia 8D se pueden guardar y restaurar");

    // Cruza 180/-180, cambia objetivos y activa/desactiva sin generar NaN o picos discontinuos grandes.
    SpatialProcessor moving; moving.setEnabled(true); moving.setPeriod(4); moving.prepare(48000);
    juce::AudioBuffer<float> cycle(2, 256); float previous = 0, maxJump = 0, maxPeak = 0;
    for (int block = 0; block < 800; ++block) {
        cycle.clear(); for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) cycle.setSample(c,i,0.15f);
        if (block == 220) { moving.setAngle(170); moving.setWidth(120); }
        if (block == 310) moving.setAngle(-170);
        if (block == 400) moving.setReverse(true);
        if (block == 500) moving.setEnabled(false);
        if (block == 600) moving.setEnabled(true);
        moving.process(cycle, 0, 256);
        for (int i = 0; i < 256; ++i) {
            const float sample = cycle.getSample(0,i); maxJump = juce::jmax(maxJump, std::abs(sample - previous)); previous = sample;
        }
        maxPeak = juce::jmax(maxPeak, cycle.getMagnitude(0,256));
    }
    expect(std::isfinite(maxPeak) && maxPeak < 0.5f && maxJump < 0.16f, "Giro, cruce de 360 grados y cambios de controles mantienen una salida estable");
    moving.setOrbit(false); moving.setAngle(42);
    for (int block = 0; block < 400; ++block) { cycle.clear(); moving.process(cycle,0,256); }
    expect(std::abs(moving.currentAngle() - 42) < 0.1f, "Desactivar el giro vuelve suavemente a la posicion fija indicada por el usuario");
    moving.setAngle(170);
    for (int block = 0; block < 80; ++block) { cycle.clear(); moving.process(cycle,0,256); }
    moving.setAngle(-170); cycle.clear(); moving.process(cycle,0,256);
    expect(moving.currentAngle() > 169 && moving.currentAngle() < 173, "Cambiar de +170 a -170 grados sigue el recorrido corto, sin dar una vuelta completa");

    OutputProtection guard; guard.prepare(48000);
    juce::AudioBuffer<float> loud(2, 1024);
    for (int i = 0; i < 1024; ++i) { loud.setSample(0,i, i % 2 ? 4.0f : -4.0f); loud.setSample(1,i,loud.getSample(0,i)*0.5f); }
    guard.process(loud, 0, 1024);
    expect(loud.getMagnitude(0, 1024) <= 0.980001f && std::abs(loud.getSample(1,100)*2 - loud.getSample(0,100)) < 1e-6f,
        "Proteccion de picos evita saturacion y conserva la relacion entre canales");
    loud.setSample(0,0,std::numeric_limits<float>::infinity()); guard.process(loud,0,1);
    expect(loud.getSample(0,0) == 0, "La salida elimina valores no finitos antes de reproducir o grabar");

    AudioRecorder recorder;
    const auto take = folder.getChildFile("spatial-take.wav");
    expect(recorder.start(take, 48000).wasOk(), "Inicia grabacion WAV estereo de 24 bits");
    expect(recorder.start(folder.getChildFile("other.wav"),48000).failed(), "No permite iniciar otra toma simultanea");
    // Tamaño no divisible por cuatro: verifica toda la cola incluyendo el ultimo frame.
    constexpr int total = 10003;
    juce::AudioBuffer<float> expected(2, total); fill(expected,48000);
    SpatialProcessor recordedSpatial; recordedSpatial.setEnabled(true); recordedSpatial.prepare(48000);
    recordedSpatial.process(expected,0,total);
    for (int pos = 0; pos < total; pos += 257) recorder.push(expected,pos,juce::jmin(257,total-pos));
    expect(std::abs(recorder.seconds() - total/48000.0) < 1e-8, "Contador usa los frames aceptados, sin depender del reloj de la UI");
    expect(recorder.stop().wasOk() && recorder.canExport(), "Finalizar vacia la cola y valida la toma");
    juce::AudioFormatManager formats; formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> read(formats.createReaderFor(take));
    expect(read && read->lengthInSamples == total && read->bitsPerSample == 24 && read->numChannels == 2 && read->sampleRate == 48000,
        "El archivo conserva cabecera, formato y numero exacto de frames, incluido el final");
    juce::AudioBuffer<float> decoded(2, total); read->read(&decoded,0,total,0,true,true);
    error = 0;
    for (int c = 0; c < 2; ++c) for (int i = 0; i < total; ++i) error = juce::jmax(error,std::abs(decoded.getSample(c,i)-expected.getSample(c,i)));
    expect(error < 0.000001f, "La grabacion contiene el audio procesado con espacial, sin alterar muestras salvo cuantizacion de 24 bits");
    read.reset();
    const auto originalSize = take.getSize();
    expect(recorder.start(take,48000).failed() && take.getSize() == originalSize, "Grabar no sobrescribe una toma existente");
    for (const auto& extension : { "wav", "flac" }) {
        const auto out = folder.getChildFile(juce::String("exported.")+extension);
        expect(AudioRecorder::exportFile(take,out).wasOk(), "Exporta una toma en WAV o FLAC sin perdida");
        std::unique_ptr<juce::AudioFormatReader> exported(formats.createReaderFor(out));
        expect(exported && exported->lengthInSamples == total && exported->sampleRate == 48000 && exported->numChannels == 2,
            "El archivo exportado se puede abrir y mantiene toda la duracion");
        juce::AudioBuffer<float> outSamples(2,total); exported->read(&outSamples,0,total,0,true,true);
        error = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < total; ++i)
            error = juce::jmax(error,std::abs(outSamples.getSample(c,i)-decoded.getSample(c,i)));
        expect(error < 0.000001f, "La exportacion preserva las muestras de ambos canales");
        exported.reset(); const auto bytes = out.getSize();
        expect(AudioRecorder::exportFile(take,out).failed() && out.getSize() == bytes, "La exportacion rechaza destinos existentes");
    }
    expect(AudioRecorder::exportFile(take,folder.getChildFile("wrong.mp3")).failed(), "Rechaza extensiones no admitidas sin crear un archivo enganoso");
    expect(recorder.start(folder.getChildFile("interrupted.wav"),44100).wasOk(), "Permite una toma posterior con otra frecuencia de muestreo");
    recorder.push(expected,0,257); recorder.deviceChanged(); recorder.push(expected,257,257);
    expect(recorder.stop().failed() && recorder.canExport(), "Cambiar dispositivo detiene y avisa, pero conserva la parte grabada valida");
    std::unique_ptr<juce::AudioFormatReader> partial(formats.createReaderFor(recorder.lastFile()));
    expect(partial && partial->lengthInSamples == 257 && partial->sampleRate == 44100, "No mezcla frecuencias al cambiar de dispositivo");
    const auto automatic = folder.getChildFile("close-flush.wav");
    { AudioRecorder closing; closing.start(automatic,48000); closing.push(expected,0,3); }
    std::unique_ptr<juce::AudioFormatReader> closed(formats.createReaderFor(automatic));
    expect(closed && closed->lengthInSamples == 3, "Cerrar el grabador vacia incluso una toma de solo tres frames");
    return checks;
}

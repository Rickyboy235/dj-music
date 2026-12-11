#include "AudioRecorder.h"
#include <cmath>

juce::Result AudioRecorder::start(const juce::File& destination, double sampleRate)
{
    if (recording.load()) return juce::Result::fail("Ya hay una grabacion en curso.");
    if (!std::isfinite(sampleRate) || sampleRate < 8000 || sampleRate > 192000)
        return juce::Result::fail("No hay un dispositivo de audio disponible.");
    if (destination.exists()) return juce::Result::fail("El archivo ya existe. Elige otro nombre.");
    const auto folder = destination.getParentDirectory().createDirectory();
    if (folder.failed()) return folder;
    std::unique_ptr<juce::OutputStream> stream = destination.createOutputStream();
    if (!stream) return juce::Result::fail("No se pudo crear el archivo de grabacion.");
    juce::WavAudioFormat wav;
    auto next = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
        .withSampleRate(sampleRate).withNumChannels(2).withBitsPerSample(24));
    if (!next) return juce::Result::fail("No se pudo iniciar el grabador WAV.");
    recordedRate = sampleRate; file = destination; valid = false;
    frames.store(0); failure.store(0);
    fifo.setTotalSize(static_cast<int>(sampleRate * 8) + 1);
    ring.setSize(2, fifo.getTotalSize()); scratch.setSize(2, 8192);
    writer = std::move(next);
    if (!startThread()) { writer.reset(); return juce::Result::fail("No se pudo iniciar el hilo de grabacion."); }
    { const juce::ScopedLock lock(publication); recording.store(true); }
    return juce::Result::ok();
}

void AudioRecorder::push(const juce::AudioBuffer<float>& buffer, int startSample, int count)
{
    if (!recording.load() || failure.load() != 0 || count <= 0) return;
    const juce::ScopedTryLock lock(publication);
    if (!lock.isLocked()) { if (recording.load()) failure.store(1); return; }
    if (!recording.load()) return;
    if (buffer.getNumChannels() < 2) { failure.store(3); return; }
    // WAV clasico: detenemos antes del limite RIFF de 4 GiB.
    if ((frames.load() + count) * 6 > 3800000000LL) { failure.store(4); return; }
    int a, n, b, m;
    fifo.prepareToWrite(count, a, n, b, m);
    if (n + m != count) { failure.store(1); return; }
    for (int c = 0; c < 2; ++c)
    {
        ring.copyFrom(c, a, buffer, c, startSample, n);
        if (m > 0) ring.copyFrom(c, b, buffer, c, startSample + n, m);
    }
    fifo.finishedWrite(count); frames.fetch_add(count); notify();
}

void AudioRecorder::run()
{
    juce::int64 sinceFlush = 0;
    while (!threadShouldExit() || fifo.getNumReady() > 0)
    {
        int a, n, b, m;
        fifo.prepareToRead(juce::jmin(8192, fifo.getNumReady()), a, n, b, m);
        if (n + m == 0) { wait(5); continue; }
        for (int c = 0; c < 2; ++c)
        {
            scratch.copyFrom(c, 0, ring, c, a, n);
            if (m > 0) scratch.copyFrom(c, n, ring, c, b, m);
        }
        fifo.finishedRead(n + m);
        if (!writer->writeFromAudioSampleBuffer(scratch, 0, n + m)) failure.store(2);
        sinceFlush += n + m;
        if (sinceFlush >= recordedRate) { if (!writer->flush()) failure.store(2); sinceFlush = 0; }
    }
    if (!writer->flush()) failure.store(2);
}

juce::Result AudioRecorder::stop()
{
    { const juce::ScopedLock lock(publication); recording.store(false); }
    if (!writer) return juce::Result::ok();
    signalThreadShouldExit(); notify(); waitForThreadToExit(-1); writer.reset();
    if (frames.load() == 0) { valid = false; return juce::Result::fail("La toma no contiene audio. Comprueba el dispositivo de salida."); }
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(file.createInputStream().release(), true));
    valid = reader && reader->lengthInSamples == frames.load() && frames.load() > 0
        && reader->numChannels == 2 && reader->sampleRate == recordedRate;
    if (!valid || failure.load() == 2) { valid = false; return juce::Result::fail("Fallo de escritura: revisa el espacio del disco. La toma puede estar incompleta."); }
    if (failure.load() == 1) return juce::Result::fail("Grabacion interrumpida: el disco no siguio el ritmo. Se conservo la parte grabada.");
    if (failure.load() == 3) return juce::Result::fail("Grabacion interrumpida al cambiar el dispositivo. Se conservo la parte grabada.");
    if (failure.load() == 4) return juce::Result::fail("Se alcanzo el limite de esta toma WAV. Inicia otra para continuar.");
    return juce::Result::ok();
}

juce::Result AudioRecorder::exportFile(const juce::File& source, const juce::File& destination)
{
    if (!source.existsAsFile()) return juce::Result::fail("La grabacion de origen no existe.");
    if (destination.exists()) return juce::Result::fail("El destino ya existe. Usa un nombre nuevo.");
    const auto extension = destination.getFileExtension().toLowerCase();
    if (extension != ".wav" && extension != ".flac") return juce::Result::fail("Elige un nombre terminado en .wav o .flac.");
    juce::WavAudioFormat wav; juce::FlacAudioFormat flac;
    std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(source.createInputStream().release(), true));
    if (!reader || reader->numChannels != 2 || reader->lengthInSamples <= 0) return juce::Result::fail("La toma no es valida.");
    if (destination.getParentDirectory().createDirectory().failed()) return juce::Result::fail("No se pudo crear la carpeta de exportacion.");
    // Solo se publica el nombre final cuando el archivo temporal esta completo.
    const auto staging = destination.getSiblingFile("." + destination.getFileName() + "." + juce::Uuid().toString() + ".part");
    const juce::ScopeGuard cleanup { [&] { if (staging.existsAsFile()) staging.deleteFile(); } };
    std::unique_ptr<juce::OutputStream> stream = staging.createOutputStream();
    juce::AudioFormat& format = extension == ".flac" ? static_cast<juce::AudioFormat&>(flac) : static_cast<juce::AudioFormat&>(wav);
    auto out = format.createWriterFor(stream, juce::AudioFormatWriterOptions()
        .withSampleRate(reader->sampleRate).withNumChannels(2).withBitsPerSample(24));
    if (!out) return juce::Result::fail("No se pudo abrir el destino.");
    if (!out->writeFromAudioReader(*reader, 0, reader->lengthInSamples)) return juce::Result::fail("Fallo al exportar: revisa el disco.");
    out.reset();
    std::unique_ptr<juce::AudioFormatReader> check(format.createReaderFor(staging.createInputStream().release(), true));
    if (!check || check->lengthInSamples != reader->lengthInSamples) return juce::Result::fail("No se pudo verificar el archivo exportado.");
    check.reset();
    if (destination.exists() || !staging.moveFileTo(destination)) return juce::Result::fail("No se pudo publicar la exportacion; elige otro destino.");
    return juce::Result::ok();
}

void OutputProtection::process(juce::AudioBuffer<float>& buffer, int start, int count)
{
    for (int i = start; i < start + count; ++i)
    {
        float peak = 0;
        for (int c = 0; c < buffer.getNumChannels(); ++c)
        {
            auto v = buffer.getSample(c, i);
            if (!std::isfinite(v)) { v = 0; buffer.setSample(c, i, 0); }
            peak = juce::jmax(peak, std::abs(v));
        }
        const float target = peak > 0.98f ? 0.98f / peak : 1;
        gain = target < gain ? target : target + release * (gain - target);
        for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.setSample(c, i, buffer.getSample(c, i) * gain);
    }
}

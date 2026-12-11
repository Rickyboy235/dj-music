#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <cmath>

// SPSC: el callback solo copia a RAM; el hilo escribe y vacia tambien la cola
// al detenerse. No se pierden las ultimas 1-3 muestras al finalizar.
class AudioRecorder final : private juce::Thread
{
public:
    AudioRecorder() : Thread("DJMusic recording") {}
    ~AudioRecorder() override { stop(); }
    juce::Result start(const juce::File& destination, double sampleRate);
    juce::Result stop();
    void push(const juce::AudioBuffer<float>& buffer, int start, int count);
    void deviceChanged() { if (recording.load()) failure.store(3); }
    bool isRecording() const { return recording.load(); }
    bool hasError() const { return failure.load() != 0; }
    double seconds() const { return static_cast<double>(frames.load()) / recordedRate; }
    const juce::File& lastFile() const { return file; }
    bool canExport() const { return valid && !isRecording(); }
    static juce::Result exportFile(const juce::File& source, const juce::File& destination);
private:
    void run() override;
    juce::CriticalSection publication;
    juce::AbstractFifo fifo { 1 };
    juce::AudioBuffer<float> ring, scratch;
    std::unique_ptr<juce::AudioFormatWriter> writer;
    std::atomic<bool> recording { false };
    std::atomic<int> failure { 0 };
    std::atomic<juce::int64> frames { 0 };
    double recordedRate = 44100;
    juce::File file;
    bool valid = false;
};

// Proteccion de picos enlazada para ambos canales: nunca altera la posicion
// estereo. Atenuacion inmediata, recuperacion suave (80 ms), techo -0.18 dBFS.
class OutputProtection
{
public:
    void prepare(double rate) { gain = 1; release = static_cast<float>(std::exp(-1.0 / (rate * 0.08))); }
    void process(juce::AudioBuffer<float>& buffer, int start, int count);
private:
    float gain = 1, release = 0.9997f;
};

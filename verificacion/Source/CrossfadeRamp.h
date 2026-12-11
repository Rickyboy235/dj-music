#pragma once
#include <juce_core/juce_core.h>
#include <cmath>

// Reloj de muestras, independiente del temporizador y de la carga de la UI.
class CrossfadeRamp
{
public:
    enum Curve { linear = 0, equalPower = 1 };
    void begin(float from, float to, juce::int64 frames, juce::int64 wait, Curve shape) {
        start = current = juce::jlimit(0.0f,1.0f,from); end = juce::jlimit(0.0f,1.0f,to);
        length = juce::jmax<juce::int64>(1,frames); remainingWait = juce::jmax<juce::int64>(0,wait);
        elapsed = 0; curve = shape; running = true;
    }
    float next() {
        if (!running) return current;
        if (remainingWait > 0) { --remainingWait; return current; }
        current = start+(end-start)*static_cast<float>(++elapsed)/static_cast<float>(length);
        if (elapsed >= length) { current = end; running = false; }
        return current;
    }
    void cancel() { running = false; }
    bool active() const { return running; }
    bool waiting() const { return running && remainingWait > 0; }
    float progress() const { return static_cast<float>(elapsed)/static_cast<float>(length); }
    Curve shape() const { return curve; }
private:
    float start = 0, end = 0, current = 0;
    juce::int64 length = 1, elapsed = 0, remainingWait = 0;
    Curve curve = linear;
    bool running = false;
};

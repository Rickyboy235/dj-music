#pragma once
#include "MusicAnalysis.h"
#include <cmath>

struct BeatGrid
{
    double bpm = 0, offset = 0;
    bool valid = false;
    static BeatGrid from(const TrackAnalysis& a) { return {a.bpm,a.beatOffset,a.gridValid}; }
    bool usable() const { return valid && std::isfinite(bpm) && bpm >= 40 && bpm <= 240 && std::isfinite(offset) && offset >= 0; }
    double nextBeat(double position) const {
        const double period = 60/bpm;
        return offset+juce::jmax(0.0,std::ceil((position-offset)/period-1e-9))*period;
    }
};
struct SyncPlan
{
    double speed = 1, targetPosition = 0, delay = 0;
    juce::String error;
    bool valid() const { return error.isEmpty(); }
};
inline SyncPlan planBeatSync(const BeatGrid& master,const BeatGrid& target,double masterPosition,double masterSpeed,
                            double targetPosition,double targetDuration)
{
    SyncPlan plan;
    if (!master.usable() || !target.usable()) { plan.error = "Falta un pulso fiable. Analiza A/B o corrige BPM y golpe manualmente."; return plan; }
    if (!std::isfinite(masterPosition) || !std::isfinite(masterSpeed) || masterSpeed < 0.8 || masterSpeed > 1.2
        || !std::isfinite(targetPosition) || !std::isfinite(targetDuration) || targetPosition < 0 || masterPosition < 0) {
        plan.error = "La posicion o velocidad no es valida."; return plan;
    }
    plan.speed = master.bpm*masterSpeed/target.bpm;
    if (plan.speed < 0.8-1e-9 || plan.speed > 1.2+1e-9) { plan.error = "La diferencia de tempo supera el ajuste de +/-20 %. Elige ritmos mas cercanos o corrige el BPM."; return plan; }
    plan.speed = juce::jlimit(0.8,1.2,plan.speed);
    plan.targetPosition = target.nextBeat(targetPosition);
    if (plan.targetPosition >= targetDuration-0.02) { plan.error = "No queda otro golpe disponible en la cancion entrante."; return plan; }
    // Margen para que el lector en segundo plano precargue el punto de entrada.
    const double next = master.nextBeat(masterPosition+0.15*masterSpeed);
    plan.delay = (next-masterPosition)/masterSpeed;
    return plan;
}

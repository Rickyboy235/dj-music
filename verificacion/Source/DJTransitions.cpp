#include "DJTransitions.h"

juce::Result DJTransitions::request(bool toB,bool fade,bool align,double seconds,CrossfadeRamp::Curve curve,BeatGrid master,BeatGrid target)
{
    auto& source = toB ? a : b; auto& incoming = toB ? b : a;
    if (!a.isLoaded() || !b.isLoaded()) return juce::Result::fail("Carga canciones en A y B.");
    if (!source.isPlaying() || source.isScheduled()) return juce::Result::fail("Reproduce primero el plato de origen.");
    if (state() == queued || mixer.transitionActive()) return juce::Result::fail("Cancela la transicion actual antes de iniciar otra.");
    if (!std::isfinite(seconds) || seconds < 0.05 || seconds > 60) return juce::Result::fail("Duracion no valida (0.05 a 60 segundos).");
    if (align) {
        if (incoming.isPlaying()) return juce::Result::fail("Pausa el plato entrante para alinear su pulso, o desactiva Alinear entrada.");
        const auto plan = planBeatSync(master,target,source.position(),source.speed(),incoming.position(),incoming.duration());
        if (!plan.valid()) return juce::Result::fail(plan.error);
        if (plan.delay >= (source.duration()-source.position())/source.speed()) return juce::Result::fail("El plato de origen termina antes del siguiente pulso.");
    }
    if(fade) {
        const auto plan=align ? planBeatSync(master,target,source.position(),source.speed(),incoming.position(),incoming.duration()) : SyncPlan{};
        const double wait=align ? plan.delay : 0;
        const double incomingTime=align ? (incoming.duration()-plan.targetPosition)/plan.speed : (incoming.duration()-incoming.position())/incoming.speed();
        if(seconds+wait>(source.duration()-source.position())/source.speed() || seconds>incomingTime)
            return juce::Result::fail("No queda suficiente audio para ese fundido. Acorta su duracion o carga otro punto de entrada.");
    }
    const juce::SpinLock::ScopedLockType lock(commandLock);
    command = {toB,fade,align,seconds,curve,master,target,a.generation(),b.generation()};
    pending = true; published.store(queued); completedDeck.store(0);
    return juce::Result::ok();
}
void DJTransitions::cancel()
{
    { const juce::SpinLock::ScopedLockType lock(commandLock); pending = false; }
    cancellation.fetch_add(1); mixer.cancelTransition(); published.store(cancelled); completedDeck.store(0);
}
void DJTransitions::beforeBlock()
{
    if (seenCancellation != cancellation.load()) { seenCancellation = cancellation.load(); tracking = false; }
    if (tracking && !mixer.transitionActive()) {
        tracking = false;
        if (mixer.transitionProgress() >= 1) { published.store(completed); completedDeck.store(directionToB ? 1 : 2); }
        else published.store(cancelled);
    }
    Command next; bool take = false;
    { const juce::SpinLock::ScopedTryLockType lock(commandLock);
      if (lock.isLocked() && pending) { next=command; pending=false; take=true; } }
    if (!take) return;
    auto& source = next.toB ? a : b; auto& incoming = next.toB ? b : a;
    if (a.generation()!=next.generationA || b.generation()!=next.generationB || !source.isPlaying() || source.isScheduled()) {
        published.store(rejected); return;
    }
    double delay = 0;
    if (next.align) {
        const auto plan = planBeatSync(next.master,next.target,source.position(),source.speed(),incoming.position(),incoming.duration());
        if (!plan.valid() || incoming.isPlaying()) { published.store(rejected); return; }
        incoming.setSpeed(plan.speed); incoming.seek(plan.targetPosition); delay=plan.delay;
        if (!incoming.playAfter(delay)) { published.store(rejected); return; }
    }
    else if (!incoming.isPlaying()) incoming.play();
    if (next.fade) {
        mixer.beginTransition(next.toB,next.seconds,next.curve,delay); directionToB=next.toB; tracking=true; published.store(mixing);
    } else published.store(synced);
}

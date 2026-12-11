#pragma once
#include "Deck.h"
#include "DJMixer.h"
#include "BeatSync.h"

class DJTransitions
{
public:
    enum State { idle, queued, synced, mixing, completed, cancelled, rejected };
    DJTransitions(Deck& first,Deck& second,DJMixer& mix) : a(first),b(second),mixer(mix) {}
    juce::Result request(bool toB,bool fade,bool align,double seconds,CrossfadeRamp::Curve curve,BeatGrid master,BeatGrid target);
    void beforeBlock();
    void cancel();
    State state() const { return static_cast<State>(published.load()); }
    int consumeCompletedDeck() { return completedDeck.exchange(0); }
private:
    struct Command {
        bool toB=true,fade=false,align=false; double seconds=6;
        CrossfadeRamp::Curve curve=CrossfadeRamp::linear;
        BeatGrid master,target; unsigned generationA=0,generationB=0;
    };
    Deck& a; Deck& b; DJMixer& mixer;
    juce::SpinLock commandLock;
    Command command;
    bool pending = false;
    std::atomic<int> published { idle }, completedDeck { 0 };
    std::atomic<unsigned> cancellation { 0 };
    unsigned seenCancellation = 0;
    bool tracking = false, directionToB = true;
};

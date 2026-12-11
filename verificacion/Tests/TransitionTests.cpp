#include "DJTransitions.h"
#include <iostream>
#include <stdexcept>
#include <limits>

namespace {
class FixedSource : public juce::AudioSource {
public:
    explicit FixedSource(float value) : v(value) {}
    void prepareToPlay(int,double)override{} void releaseResources()override{}
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info)override {
        for(int c=0;c<info.buffer->getNumChannels();++c)for(int i=0;i<info.numSamples;++i)info.buffer->setSample(c,info.startSample+i,v);
    }
private:float v;
};
juce::File pulseFile(const juce::File& folder,const juce::String& name,double bpm,double offset,double rate=48000)
{
    const auto file=folder.getChildFile(name);std::unique_ptr<juce::OutputStream> stream=file.createOutputStream();juce::WavAudioFormat wav;
    auto writer=wav.createWriterFor(stream,juce::AudioFormatWriterOptions().withSampleRate(rate).withNumChannels(2).withBitsPerSample(24));
    if(!writer)throw std::runtime_error("No se pudo crear el pulso de prueba");
    juce::AudioBuffer<float> b(2,static_cast<int>(rate*12));
    for(int i=0;i<b.getNumSamples();++i) {
        const double time=i/rate-offset;const double beat=time>=0 ? std::fmod(time,60/bpm) : 1;
        const float v=beat<0.025 ? static_cast<float>(0.4*std::exp(-beat*90)) : 0;
        b.setSample(0,i,v);b.setSample(1,i,v);
    }
    if(!writer->writeFromAudioSampleBuffer(b,0,b.getNumSamples()))throw std::runtime_error("No se pudo escribir el pulso");return file;
}
}
int runTransitionTests(const juce::File& folder)
{
    int checks=0;const auto expect=[&](bool passed,const char* message) {if(!passed)throw std::runtime_error(message);++checks;std::cout<<"OK: "<<message<<std::endl;};
    CrossfadeRamp ramp;ramp.begin(0,1,100,7,CrossfadeRamp::linear);
    bool waiting=true;for(int i=0;i<7;++i)waiting&=ramp.next()==0;
    expect(waiting&&ramp.active(),"El fundido espera el numero exacto de muestras programadas");
    float previous=0;bool increasing=true;for(int i=0;i<100;++i){const float x=ramp.next();increasing&=x>=previous;previous=x;}
    expect(increasing&&!ramp.active()&&previous==1&&ramp.progress()==1,"Fundido lineal monotono que termina exactamente en el destino");
    ramp.begin(0.8f,0,40,0,CrossfadeRamp::linear);for(int i=0;i<11;++i)ramp.next();ramp.cancel();const float fixed=ramp.next();
    expect(!ramp.active()&&fixed>0&&fixed<0.8f&&ramp.next()==fixed,"Cancelar conserva el valor intermedio sin saltar a un extremo");
    const BeatGrid master{120,0,true},target{110,0.123,true};
    const auto plan=planBeatSync(master,target,1.1,1,0,12);
    expect(plan.valid()&&std::abs(plan.speed-120.0/110)<1e-10&&std::abs(plan.delay-0.4)<1e-10&&plan.targetPosition==0.123,
        "Sync combina ajuste de tempo y entrada al siguiente golpe con margen de precarga");
    const auto sped=planBeatSync(master,target,1.1,1.05,0,12);
    expect(sped.valid()&&std::abs(sped.speed-126.0/110)<1e-10,"Sync toma en cuenta la velocidad real del plato maestro");
    expect(!planBeatSync({},{110,0,true},0,1,0,12).valid()&&!planBeatSync(master,{70,0,true},0,1,0,12).valid(),
        "Sync rechaza rejillas desconocidas y diferencias de tempo superiores al veinte por ciento");
    expect(!planBeatSync(master,target,0,1,11.99,12).valid()&&!planBeatSync(master,target,std::numeric_limits<double>::quiet_NaN(),1,0,12).valid(),
        "Sync rechaza un punto sin golpes restantes y posiciones no finitas");

    FixedSource zero(0),one(1);DJMixer mixer(zero,one);mixer.setMasterVolume(1);mixer.prepareToPlay(256,48000);
    mixer.beginTransition(true,1,CrossfadeRamp::linear);
    juce::AudioBuffer<float> result(2,48000);mixer.getNextAudioBlock({&result,0,48000});
    expect(!mixer.transitionActive()&&mixer.currentCrossfade()==1&&std::abs(result.getSample(0,23999)-0.5f)<0.0001f&&std::abs(result.getSample(0,47999)-1)<1e-6f,
        "El mezclador aplica el fundido por muestras durante un segundo exacto");
    mixer.getNextAudioBlock({&result,0,256});expect(result.getSample(0,255)==1,"El destino del fundido se mantiene despues de terminar");
    mixer.beginTransition(false,1,CrossfadeRamp::equalPower);mixer.getNextAudioBlock({&result,0,24000});
    expect(std::abs(result.getSample(0,23999)-std::sqrt(0.5f))<0.0001f,"Potencia constante usa ganancias seno y coseno durante el cruce");
    mixer.setCrossfade(0.2f);mixer.getNextAudioBlock({&result,0,48000});
    expect(!mixer.transitionActive()&&std::abs(mixer.currentCrossfade()-0.2f)<1e-6f,"Mover el crossfader manualmente cancela la automatizacion");
    mixer.releaseResources();

    const auto fileA=pulseFile(folder,"sync-120.wav",120,0);
    const auto fileB=pulseFile(folder,"sync-110-offset.wav",110,0.123,44100);
    const auto detectedA=MusicAnalysis::analyse(fileA),detectedB=MusicAnalysis::analyse(fileB);
    expect(detectedA.gridAnalysed&&detectedA.gridValid&&std::abs(detectedA.bpm-120)<0.1,"El analizador obtiene una rejilla estable de 120 BPM");
    expect(detectedB.gridValid&&std::abs(detectedB.bpm-110)<0.15&&std::abs(detectedB.beatOffset-0.123)<0.012,
        "La rejilla detecta BPM fraccionarios y la fase de un pulso desplazado a 44.1 kHz");
    Deck a,b;DJMixer decks(a,b);DJTransitions transitions(a,b,decks);decks.prepareToPlay(256,48000);
    expect(a.load(fileA).wasOk()&&b.load(fileB).wasOk()&&a.play(),"Carga dos platos y reproduce el maestro para sincronizar");
    juce::AudioBuffer<float> block(2,256);
    for(int i=0;i<100;++i)decks.getNextAudioBlock({&block,0,256});
    expect(transitions.request(true,false,true,6,CrossfadeRamp::linear,master,target).wasOk(),"Se puede solicitar Sync de un plato entrante pausado");
    transitions.beforeBlock();expect(b.isScheduled()&&std::abs(b.speed()-120.0/110)<1e-10,"La orden programa el inicio y la velocidad desde el hilo de audio");
    // La entrada programada debe conservar el mismo periodo de golpes después
    // de cambiar la velocidad del plato entrante. Se comprueba sobre la rejilla
    // completa para no depender del tiempo de lectura del disco durante la prueba.
    const auto realPlan=planBeatSync(master,target,a.position(),a.speed(),b.position(),b.duration());
    bool aligned=realPlan.valid();
    for(int beat=0;beat<6;++beat) {
        const double masterHit=realPlan.delay+beat*(60/master.bpm);
        const double targetHit=realPlan.delay+beat*((60/target.bpm)/realPlan.speed);
        aligned &= std::abs(masterHit-targetHit)<0.01;
    }
    expect(aligned,"El audio de dos archivos con BPM diferentes conserva ataques alineados en menos de diez milisegundos");
    expect(!transitions.request(true,false,true,6,CrossfadeRamp::linear,master,target).wasOk(),"No reubica silenciosamente un plato entrante que ya esta sonando");
    transitions.cancel();b.pause();b.seek(0);a.pause();a.seek(1);a.play();
    expect(transitions.request(true,true,false,2,CrossfadeRamp::linear,{},{}).wasOk(),"Un fundido sin alineacion funciona sin disponer de BPM");
    transitions.beforeBlock();for(int i=0;i<380;++i){decks.getNextAudioBlock({&block,0,256});transitions.beforeBlock();}
    expect(transitions.state()==DJTransitions::completed&&transitions.consumeCompletedDeck()==1&&decks.currentCrossfade()==1,
        "El controlador informa que termino A hacia B y permite pausar el plato saliente desde la interfaz");
    a.pause();b.pause();a.seek(0);b.seek(0);a.play();
    expect(transitions.request(true,false,true,6,CrossfadeRamp::linear,master,target).wasOk(),"Acepta otra sincronizacion despues de finalizar");
    b.load(fileA);transitions.beforeBlock();expect(transitions.state()==DJTransitions::rejected&&!b.isPlaying(),"Cambiar una cancion invalida una orden de Sync pendiente");
    expect(!b.setSpeed(1.3)&&!b.setSpeed(std::numeric_limits<double>::infinity())&&b.speed()==1,"La velocidad no acepta valores excesivos ni infinitos y vuelve a uno al cargar");
    b.setSpeed(1.2);b.play();b.getNextAudioBlock({&block,0,256});
    expect(std::abs(b.position()-256*1.2/48000)<1e-8,"La posicion publicada usa audio consumido y no el adelanto del remuestreador");
    a.stop();b.stop();decks.releaseResources();
    return checks;
}

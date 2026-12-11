#include "EffectsProcessor.h"
#include "DJMixer.h"
#include "AudioRecorder.h"
#include <iostream>
#include <stdexcept>
#include <limits>

namespace {
struct SilentSource : juce::AudioSource {
    void prepareToPlay(int,double) override {}
    void releaseResources() override {}
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override { info.clearActiveBufferRegion(); }
};
struct ToneSource : juce::AudioSource {
    double rate = 48000, phase = 0;
    void prepareToPlay(int,double sr) override { rate = sr; phase = 0; }
    void releaseResources() override {}
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override {
        for (int i = 0; i < info.numSamples; ++i) {
            const float value = 0.2f * static_cast<float>(std::sin(phase));
            phase += 2*juce::MathConstants<double>::pi*4000/rate;
            for (int c = 0; c < info.buffer->getNumChannels(); ++c) info.buffer->setSample(c,info.startSample+i,value);
        }
    }
};
void tone(juce::AudioBuffer<float>& b,double rate,double hz) {
    for (int i = 0; i < b.getNumSamples(); ++i) {
        const float value = 0.2f*static_cast<float>(std::sin(2*juce::MathConstants<double>::pi*hz*i/rate));
        b.setSample(0,i,value); b.setSample(1,i,-value);
    }
}
}

int runEffectsTests(const juce::File& folder)
{
    int checks = 0;
    const auto expect = [&](bool passed,const char* message) {
        if (!passed) throw std::runtime_error(message);
        ++checks; std::cout << "OK: " << message << std::endl;
    };
    for (double rate : {16000.0,44100.0,48000.0,96000.0}) {
        EffectsProcessor fx; fx.prepare(rate,257);
        juce::AudioBuffer<float> b(2,12003); tone(b,rate,1300); const auto dry = b;
        fx.process(b,3,11997);
        bool equal = true;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) equal &= b.getSample(c,i) == dry.getSample(c,i);
        expect(equal,"Efectos apagados conservan exactamente el audio estereo y los bordes a distintas frecuencias");
        fx.setFilterMode(EffectsProcessor::lowPass); fx.setCutoff(400); fx.process(b,0,b.getNumSamples());
        expect(b.getRMSLevel(0,6000,6000) < dry.getRMSLevel(0,6000,6000)*0.3f,"Filtro pasa bajos atenua las frecuencias superiores al corte");
    }
    EffectsProcessor hp; hp.setFilterMode(EffectsProcessor::highPass); hp.setCutoff(2000); hp.prepare(48000,512);
    juce::AudioBuffer<float> bass(2,24000); tone(bass,48000,100); hp.process(bass,0,24000);
    expect(bass.getRMSLevel(0,12000,12000) < 0.002f,"Filtro pasa altos elimina graves de una senal de prueba");

    EffectsProcessor echo; echo.setEchoEnabled(true); echo.setEchoTime(100); echo.setEchoMix(1); echo.setFeedback(0.5f); echo.prepare(48000,257);
    juce::AudioBuffer<float> warm(2,10000); warm.clear(); echo.process(warm,0,10000);
    juce::AudioBuffer<float> impulse(2,24000); impulse.clear(); impulse.setSample(0,0,0.5f); impulse.setSample(1,0,-0.5f);
    echo.process(impulse,0,24000);
    expect(std::abs(impulse.getSample(0,4800)-0.5f) < 0.0001f && impulse.getMagnitude(0,1,4798) < 0.0001f,
        "Eco produce la primera repeticion exactamente a los milisegundos elegidos");
    expect(impulse.getMagnitude(0,9598,20) > 0.05f && impulse.getMagnitude(0,14398,20) < impulse.getMagnitude(0,9598,20),
        "Realimentacion genera repeticiones que disminuyen de nivel");
    expect(std::abs(impulse.getSample(0,4800)+impulse.getSample(1,4800)) < 1e-7f,
        "El eco conserva la polaridad independiente de los canales estereo");

    EffectsProcessor room; room.setReverbEnabled(true); room.setReverbMix(1); room.prepare(48000,257);
    warm.clear(); room.process(warm,0,10000);
    juce::AudioBuffer<float> reverb(2,48000); reverb.clear(); reverb.setSample(0,0,0.5f); reverb.setSample(1,0,-0.5f);
    room.process(reverb,0,48000);
    expect(reverb.getMagnitude(0,1000,30000) > 0.001f && reverb.getMagnitude(1,1000,30000) > 0.001f,
        "La reverberacion produce una cola incluso para musica estereo en contrafase");
    expect(reverb.getRMSLevel(0,1000,10000) > reverb.getRMSLevel(0,35000,10000),"La cola de reverberacion decae con el tiempo");

    EffectsProcessor full, divided;
    for (auto* fx : {&full,&divided}) {
        fx->setFilterMode(EffectsProcessor::highPass); fx->setCutoff(300);
        fx->setEchoEnabled(true); fx->setEchoTime(73); fx->setFeedback(0.7f);
        fx->setReverbEnabled(true); fx->setReverbMix(0.3f); fx->prepare(48000,512);
    }
    juce::AudioBuffer<float> a(2,20003); tone(a,48000,750); auto b = a;
    full.process(a,0,a.getNumSamples());
    for (int offset = 0; offset < b.getNumSamples(); offset += 113) divided.process(b,offset,juce::jmin(113,b.getNumSamples()-offset));
    float difference = 0;
    for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) difference = juce::jmax(difference,std::abs(a.getSample(c,i)-b.getSample(c,i)));
    expect(difference < 0.00001f,"Filtro, eco y sala producen la misma salida con bloques de tamanos diferentes");

    // Cambios de tiempo durante una senal continua: dos lecturas fundidas,
    // sin saltar directamente de una posicion del buffer de retardo a otra.
    EffectsProcessor change; change.setEchoEnabled(true); change.setEchoMix(0.7f); change.setFeedback(0.8f); change.prepare(48000,256);
    juce::AudioBuffer<float> changing(2,256); float last = 0, jump = 0, peak = 0;
    for (int block = 0; block < 400; ++block) {
        tone(changing,48000,375); // 256 muestras contienen exactamente dos ciclos.
        if (block % 30 == 0) change.setEchoTime(block % 60 == 0 ? 51.3f : 1377.7f);
        if (block == 300) change.setEchoEnabled(false);
        change.process(changing,0,256);
        for (int i = 0; i < 256; ++i) { const float v = changing.getSample(0,i); jump = juce::jmax(jump,std::abs(v-last)); last = v; }
        peak = juce::jmax(peak,changing.getMagnitude(0,256));
    }
    expect(std::isfinite(peak) && peak < 3 && jump < 0.15f,"Cambiar el tiempo de eco y apagarlo mantiene la salida finita y sin saltos grandes");
    change.setReverbEnabled(true); change.setReverbMix(1); change.setFilterMode(EffectsProcessor::lowPass);
    change.process(changing,0,256); change.resetSettings();
    for (int i = 0; i < 30; ++i) { changing.clear(); change.process(changing,0,256); }
    expect(changing.getMagnitude(0,256) < 1e-7f && !change.isEchoEnabled() && !change.isReverbEnabled() && change.getFilterMode() == 0,
        "Restablecer devuelve los controles a bypass y vacia las colas despues del fundido");

    change.setEchoTime(std::numeric_limits<float>::quiet_NaN()); change.setFeedback(9); change.setCutoff(-100);
    change.setReverbMix(std::numeric_limits<float>::infinity());
    expect(change.getEchoTime() == 350 && change.getFeedback() == 0.8f && change.getCutoff() == 20 && change.getReverbMix() == 0.2f,
        "Parametros no finitos y realimentacion excesiva se limitan de forma segura");
    change.setEchoEnabled(true); change.setFilterMode(EffectsProcessor::highPass); change.setReverbEnabled(true);
    const auto settings = folder.getChildFile("effects-test.json"); settings.replaceWithText(juce::JSON::toString(change.state()));
    EffectsProcessor restored; restored.restore(juce::JSON::parse(settings.loadFileAsString()));
    expect(restored.isEchoEnabled() && restored.isReverbEnabled() && restored.getFeedback() == change.getFeedback()
        && restored.getFilterMode() == change.getFilterMode() && restored.getCutoff() == change.getCutoff(),
        "Los ajustes de efectos conservan sus valores al guardar y leer JSON");

    ToneSource sourceA,sourceB; DJMixer mixer(sourceA,sourceB);
    mixer.setMasterVolume(1); mixer.effectsA.setFilterMode(EffectsProcessor::lowPass); mixer.effectsA.setCutoff(100);
    mixer.prepareToPlay(512,48000);
    juce::AudioBuffer<float> output(2,24000); mixer.getNextAudioBlock({&output,0,24000});
    const float quietA = output.getRMSLevel(0,12000,12000);
    mixer.setCrossfade(1); mixer.getNextAudioBlock({&output,0,24000});
    expect(quietA < 0.002f && output.getRMSLevel(0,12000,12000) > 0.1f,
        "Efectos del plato A no alteran el plato B al mover el crossfader");
    mixer.releaseResources();
    ToneSource personalTone; SilentSource silence; EffectsProcessor personalFx;
    personalFx.setEchoEnabled(true); personalFx.setEchoTime(100); personalFx.setFeedback(0.8f);
    personalFx.setReverbEnabled(true);
    DJMixer personalMixer(personalTone,silence,&personalFx); personalMixer.setMasterVolume(1); personalMixer.prepareToPlay(512,48000);
    personalMixer.getNextAudioBlock({&output,0,24000}); personalMixer.setMasterVolume(0); personalMixer.getNextAudioBlock({&output,0,24000});
    expect(output.getMagnitude(0,12000,12000) < 1e-7f,"Volumen general a cero silencia tambien las colas de efectos del modo personal");
    personalMixer.releaseResources();

    AudioRecorder recorder; const auto take = folder.getChildFile("effects-recording.wav");
    expect(recorder.start(take,48000).wasOk(),"Se puede iniciar una toma de audio con efectos");
    recorder.push(a,0,a.getNumSamples()); expect(recorder.stop().wasOk(),"El audio con filtro, eco y reverberacion se finaliza correctamente");
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(take.createInputStream().release(),true));
    juce::AudioBuffer<float> decoded(2,a.getNumSamples());
    const bool valid = reader && reader->lengthInSamples == a.getNumSamples() && reader->read(&decoded,0,a.getNumSamples(),0,true,true);
    difference = 0;
    if (valid) for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) difference = juce::jmax(difference,std::abs(a.getSample(c,i)-decoded.getSample(c,i)));
    expect(valid && difference < 0.000001f,"La toma contiene las muestras procesadas por los tres efectos");
    return checks;
}

#include "TransitionsPanel.h"

TransitionsPanel::TransitionsPanel()
{
    for (auto* c : std::initializer_list<juce::Component*>{ &analyse,&syncB,&syncA,&normal,&fadeB,&fadeA,&cancel,&heading,
        &fadeHeading,&durationLabel,&duration,&units,&shape,&alignEntry,&stateLabel,&note }) addAndMakeVisible(c);
    heading.setText("Pulso y sincronizacion DJ",juce::dontSendNotification);
    fadeHeading.setText("Fundido automatico",juce::dontSendNotification);
    durationLabel.setText("Duracion en segundos",juce::dontSendNotification);
    for (size_t i=0;i<2;++i) {
        for (auto* c : std::initializer_list<juce::Component*>{ &deckInfo[i],&bpmLabels[i],&offsetLabels[i],&bpm[i],&offset[i],&apply[i],&mark[i] }) addAndMakeVisible(c);
        bpmLabels[i].setText(i==0 ? "BPM A" : "BPM B",juce::dontSendNotification);
        offsetLabels[i].setText("Golpe (s)",juce::dontSendNotification);
        bpm[i].setInputRestrictions(8,"0123456789."); offset[i].setInputRestrictions(12,"0123456789.");
        apply[i].setButtonText("Aplicar"); mark[i].setButtonText(i==0 ? "Marcar golpe A" : "Marcar golpe B");
        apply[i].onClick=[this,i] { if(onGrid)onGrid(i==0,bpm[i].getText().getDoubleValue(),offset[i].getText().getDoubleValue(),false); };
        mark[i].onClick=[this,i] { if(onGrid)onGrid(i==0,bpm[i].getText().getDoubleValue(),0,true); };
    }
    duration.setSliderStyle(juce::Slider::LinearHorizontal); duration.setTextBoxStyle(juce::Slider::TextBoxRight,false,70,24);
    duration.setRange(0.5,30,0.1); duration.setValue(6,juce::dontSendNotification); duration.setTextValueSuffix(" s");
    units.addItem("Usar segundos",1); for(int n : {4,8,16,32})units.addItem(juce::String(n)+" golpes del origen",n);
    units.setSelectedId(1,juce::dontSendNotification);
    shape.addItem("Fundido lineal",1); shape.addItem("Potencia constante",2); shape.setSelectedId(1,juce::dontSendNotification);
    note.setText("Sync ajusta velocidad y tambien tono (+/-20 %).\nEl pulso automatico es estimado; puedes corregirlo.\nNo detecta compases ni cambios de tempo.",juce::dontSendNotification);
    note.setFont(juce::Font(juce::FontOptions(12.0f)));
    analyse.onClick=[this] {if(onAnalyse)onAnalyse();};
    syncB.onClick=[this] {if(onAction)onAction(true,false);}; syncA.onClick=[this] {if(onAction)onAction(false,false);};
    fadeB.onClick=[this] {if(onAction)onAction(true,true);}; fadeA.onClick=[this] {if(onAction)onAction(false,true);};
    normal.onClick=[this] {if(onNormal)onNormal();}; cancel.onClick=[this] {if(onCancel)onCancel();};
    duration.onValueChange=[this] {if(onSettings)onSettings();};
    units.onChange=[this] {duration.setEnabled(beatCount()==0);if(onSettings)onSettings();};
    shape.onChange=[this] {if(onSettings)onSettings();}; alignEntry.onClick=[this] {if(onSettings)onSettings();};
}
void TransitionsPanel::updateDeck(bool intoA,const juce::String& path,const TrackAnalysis* data,const Deck& deck)
{
    const size_t i=intoA ? 0 : 1; const double tempo=data ? data->bpm : 0, anchor=data ? data->beatOffset : 0;
    juce::String text=intoA ? "A: " : "B: ";
    if(path.isEmpty())text+="sin cancion";
    else if(tempo>0)text+=juce::String(tempo,2)+" BPM "+(data->gridManual ? "manual" : "estimado")
        +"\nReal: "+juce::String(tempo*deck.speed(),2)+" | "+juce::String(deck.speed()*100,1)+" %"
        +(data->gridValid ? " | pulso listo" : " | revisar golpe");
    else text+="analiza o ingresa BPM\nVelocidad: "+juce::String(deck.speed()*100,1)+" %";
    deckInfo[i].setText(text,juce::dontSendNotification);
    if (path!=lastPath[i] || tempo!=lastBpm[i] || anchor!=lastOffset[i]) {
        if(!bpm[i].hasKeyboardFocus(true) && !offset[i].hasKeyboardFocus(true)) {
            bpm[i].setText(tempo>0 ? juce::String(tempo,2) : juce::String(),false);
            offset[i].setText(juce::String(anchor,3),false);
            lastPath[i]=path;lastBpm[i]=tempo;lastOffset[i]=anchor;
        }
    }
}
juce::var TransitionsPanel::settings() const
{
    auto* o=new juce::DynamicObject();o->setProperty("seconds",seconds());o->setProperty("units",units.getSelectedId());
    o->setProperty("curve",shape.getSelectedId());o->setProperty("align",align());return juce::var(o);
}
void TransitionsPanel::restore(const juce::var& value)
{
    if(const auto* o=value.getDynamicObject()) {
        const double seconds=static_cast<double>(o->getProperty("seconds")); if(std::isfinite(seconds)&&seconds>=0.5&&seconds<=30)duration.setValue(seconds,juce::dontSendNotification);
        const int id=static_cast<int>(o->getProperty("units"));if(id==1||id==4||id==8||id==16||id==32)units.setSelectedId(id,juce::dontSendNotification);
        shape.setSelectedId(static_cast<int>(o->getProperty("curve"))==2 ? 2 : 1,juce::dontSendNotification);
        alignEntry.setToggleState(static_cast<bool>(o->getProperty("align")),juce::dontSendNotification);duration.setEnabled(beatCount()==0);
    }
}
void TransitionsPanel::resized()
{
    auto area=getLocalBounds().reduced(6);heading.setBounds(area.removeFromTop(25));analyse.setBounds(area.removeFromTop(28));
    for(size_t i=0;i<2;++i) {
        area.removeFromTop(8);deckInfo[i].setBounds(area.removeFromTop(40));
        auto row=area.removeFromTop(28);bpmLabels[i].setBounds(row.removeFromLeft(52));bpm[i].setBounds(row.removeFromLeft(80));row.removeFromLeft(6);apply[i].setBounds(row);
        area.removeFromTop(4);row=area.removeFromTop(28);offsetLabels[i].setBounds(row.removeFromLeft(70));offset[i].setBounds(row.removeFromLeft(76));mark[i].setBounds(row);
    }
    area.removeFromTop(10);auto row=area.removeFromTop(30);syncB.setBounds(row.removeFromLeft(row.getWidth()/2));syncA.setBounds(row);
    area.removeFromTop(4);normal.setBounds(area.removeFromTop(28));area.removeFromTop(10);
    fadeHeading.setBounds(area.removeFromTop(25));durationLabel.setBounds(area.removeFromTop(22));duration.setBounds(area.removeFromTop(30));
    units.setBounds(area.removeFromTop(30));area.removeFromTop(4);shape.setBounds(area.removeFromTop(30));alignEntry.setBounds(area.removeFromTop(30));
    row=area.removeFromTop(30);fadeB.setBounds(row.removeFromLeft(row.getWidth()/2));fadeA.setBounds(row);area.removeFromTop(6);
    cancel.setBounds(area.removeFromTop(28));stateLabel.setBounds(area.removeFromTop(48));note.setBounds(area.removeFromTop(64));
}

#include "MainComponent.h"

void MainComponent::initializeEffects()
{
    effectsViewport.setViewedComponent(&effectsPanel,false);
    effectsViewport.setScrollBarsShown(true,false);
    effectsViewport.setScrollBarThickness(12);
    const auto state = juce::JSON::parse(libraryFile().getSiblingFile("effects.json").loadFileAsString());
    if (const auto* root = state.getDynamicObject()) {
        personal.effects.restore(root->getProperty("personal"));
        mixer.effectsA.restore(root->getProperty("a")); mixer.effectsB.restore(root->getProperty("b"));
    }
    effectsTarget.onChange = [this] { bindEffects(); };
    effectsPanel.onChange = [this] { effectsDirty = true; effectsSaveTicks = 0; };
}
void MainComponent::bindEffects()
{
    const int target = effectsTarget.getSelectedId();
    effectsPanel.bind(target == 3 ? mixer.effectsB : target == 2 ? mixer.effectsA : personal.effects);
}
void MainComponent::saveEffects()
{
    if (!effectsDirty) return;
    auto* root = new juce::DynamicObject();
    root->setProperty("personal",personal.effects.state());
    root->setProperty("a",mixer.effectsA.state()); root->setProperty("b",mixer.effectsB.state());
    const auto file = libraryFile().getSiblingFile("effects.json");
    if (file.getParentDirectory().createDirectory().wasOk() && file.replaceWithText(juce::JSON::toString(juce::var(root)))) effectsDirty = false;
    else status.setText("No se pudieron guardar los efectos.",juce::dontSendNotification);
    effectsSaveTicks = 0;
}

#include "RecommendationPanel.h"

RecommendationPanel::RecommendationPanel()
{
    heading.setText("Recomendaciones", juce::dontSendNotification);
    for (juce::Component* control : std::initializer_list<juce::Component*>{
        &heading, &referenceLabel, &queueLabel, &analysisLabel, &list, &loadA, &loadB })
        addAndMakeVisible(control);
    referenceLabel.setJustificationType(juce::Justification::topLeft);
    queueLabel.setJustificationType(juce::Justification::topLeft);
    analysisLabel.setJustificationType(juce::Justification::topLeft);
    list.setModel(this);
    list.setRowHeight(66);
    list.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff202632));
    loadA.onClick = [this] { loadSelected(true); };
    loadB.onClick = [this] { loadSelected(false); };
}
void RecommendationPanel::update(const std::vector<Recommendation>& entries,
    const juce::String& reference, const juce::String& queueText, const juce::String& progress)
{
    juce::String selected;
    const int oldRow = list.getSelectedRow();
    if (oldRow >= 0 && oldRow < static_cast<int>(items.size())) selected = items[static_cast<size_t>(oldRow)].path;
    items = entries;
    int row = 0;
    for (size_t i = 0; i < items.size(); ++i) if (items[i].path == selected) row = static_cast<int>(i);
    referenceLabel.setText(reference, juce::dontSendNotification);
    queueLabel.setText(queueText, juce::dontSendNotification);
    analysisLabel.setText(progress, juce::dontSendNotification);
    list.updateContent();
    list.selectRow(row);
    list.repaint();
    loadA.setEnabled(!items.empty());
    loadB.setEnabled(!items.empty());
}
void RecommendationPanel::loadSelected(bool intoA)
{
    const int row = list.getSelectedRow();
    if (row >= 0 && row < static_cast<int>(items.size()) && onLoad)
        onLoad(items[static_cast<size_t>(row)].path, intoA);
}
void RecommendationPanel::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (selected && !items.empty()) g.fillAll(juce::Colour(0xff365d92));
    g.setColour(juce::Colours::white);
    if (items.empty())
    {
        g.drawFittedText("Analiza la lista y carga una cancion para ver sugerencias.",
                         8, 4, width - 16, height - 8, juce::Justification::centredLeft, 3);
        return;
    }
    if (row < 0 || row >= static_cast<int>(items.size())) return;
    const auto& item = items[static_cast<size_t>(row)];
    g.drawText(juce::File(item.path).getFileNameWithoutExtension(), 8, 2, width - 16, 24,
               juce::Justification::centredLeft, true);
    g.setColour(juce::Colour(0xffc5d3e0));
    g.drawFittedText(item.reason, 8, 27, width - 16, height - 30, juce::Justification::topLeft, 2);
}
void RecommendationPanel::resized()
{
    auto area = getLocalBounds();
    heading.setBounds(area.removeFromTop(24));
    referenceLabel.setBounds(area.removeFromTop(44));
    analysisLabel.setBounds(area.removeFromBottom(46));
    queueLabel.setBounds(area.removeFromBottom(94));
    auto buttons = area.removeFromBottom(32);
    loadA.setBounds(buttons.removeFromLeft(buttons.getWidth() / 2).reduced(2, 0));
    loadB.setBounds(buttons.reduced(2, 0));
    area.removeFromBottom(8);
    list.setBounds(area);
}

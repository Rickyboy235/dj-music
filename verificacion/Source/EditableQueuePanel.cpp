#include "EditableQueuePanel.h"

EditableQueuePanel::EditableQueuePanel(ListeningQueue& source) : queue(source)
{
    for (juce::Component* c : std::initializer_list<juce::Component*>{ &title, &hint, &list, &up, &down, &remove })
        addAndMakeVisible(c);
    hint.setText("Arrastra para ordenar. La cola no cambia tu lista.", juce::dontSendNotification);
    hint.setJustificationType(juce::Justification::topLeft);
    list.setModel(this);
    list.setRowHeight(42);
    list.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff202632));
    up.onClick = [this] { moveSelected(-1); };
    down.onClick = [this] { moveSelected(1); };
    remove.onClick = [this] { if (queue.remove(list.getSelectedRow())) { refresh(); if (onChange) onChange(); } };
    refresh();
}
void EditableQueuePanel::refresh()
{
    if (seenRevision == queue.revision()) return;
    seenRevision = queue.revision();
    title.setText("En cola (" + juce::String(queue.size()) + ")", juce::dontSendNotification);
    list.updateContent();
    list.repaint();
}
void EditableQueuePanel::moveSelected(int delta)
{
    const int row = list.getSelectedRow();
    if (queue.move(row, row + delta))
    {
        refresh();
        list.selectRow(row + delta);
        if (onChange) onChange();
    }
}
void EditableQueuePanel::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= queue.size()) return;
    const auto& item = queue.entries()[static_cast<size_t>(row)];
    if (selected) g.fillAll(juce::Colour(0xff365d92));
    g.setColour(juce::Colours::white);
    g.drawText(juce::String(row + 1) + ". " + juce::File(item.path).getFileNameWithoutExtension(),
        8, 0, width - 16, height, juce::Justification::centredLeft, true);
}
juce::var EditableQueuePanel::getDragSourceDescription(const juce::SparseSet<int>& rows)
{
    const int row = rows.isEmpty() ? -1 : rows[0];
    return row >= 0 && row < queue.size() ? juce::var("personal-queue:" + juce::String(queue.entries()[static_cast<size_t>(row)].id)) : juce::var();
}
bool EditableQueuePanel::isInterestedInDragSource(const SourceDetails& details)
{
    return details.description.toString().startsWith("personal-queue:");
}
void EditableQueuePanel::itemDropped(const SourceDetails& details)
{
    const auto id = details.description.toString().fromFirstOccurrenceOf(":", false, false).getLargeIntValue();
    int from = -1;
    for (int i = 0; i < queue.size(); ++i) if (queue.entries()[static_cast<size_t>(i)].id == id) from = i;
    const auto point = list.getLocalPoint(this, details.localPosition);
    int to = list.getInsertionIndexForPosition(point.x, point.y);
    if (to > from) --to;
    to = juce::jlimit(0, juce::jmax(0, queue.size() - 1), to);
    if (queue.move(from, to)) { refresh(); list.selectRow(to); if (onChange) onChange(); }
}
void EditableQueuePanel::resized()
{
    auto area = getLocalBounds();
    title.setBounds(area.removeFromTop(28));
    hint.setBounds(area.removeFromTop(43));
    auto buttons = area.removeFromBottom(32);
    const int width = buttons.getWidth() / 3;
    up.setBounds(buttons.removeFromLeft(width).reduced(2, 0));
    down.setBounds(buttons.removeFromLeft(width).reduced(2, 0));
    remove.setBounds(buttons.reduced(2, 0));
    area.removeFromBottom(8);
    list.setBounds(area);
}

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "ListeningQueue.h"

class EditableQueuePanel final : public juce::Component, private juce::ListBoxModel,
    public juce::DragAndDropContainer, public juce::DragAndDropTarget
{
public:
    explicit EditableQueuePanel(ListeningQueue& queue);
    ~EditableQueuePanel() override { list.setModel(nullptr); }
    std::function<void()> onChange;
    void refresh();
    void resized() override;
    bool isInterestedInDragSource(const SourceDetails& details) override;
    void itemDropped(const SourceDetails& details) override;
private:
    int getNumRows() override { return queue.size(); }
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override;
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rows) override;
    void moveSelected(int delta);
    ListeningQueue& queue;
    int seenRevision = -1;
    juce::Label title, hint;
    juce::ListBox list;
    juce::TextButton up { "Subir" }, down { "Bajar" }, remove { "Quitar" };
};

#pragma once
#include "PlaybackQueue.h"

struct QueueEntry
{
    juce::int64 id = 0;
    juce::String path;
    bool manual = false;
};

// La cola personal es independiente del orden de las listas de la biblioteca.
class ListeningQueue
{
public:
    const std::vector<QueueEntry>& entries() const { return items; }
    int size() const { return static_cast<int>(items.size()); }
    int revision() const { return changes; }
    void add(const juce::String& path, bool playNext);
    bool remove(int index);
    bool move(int from, int to);
    bool take(QueueEntry& entry);
    void returnToFront(const QueueEntry& entry);
    void replace(const juce::StringArray& paths, PlaybackQueue::Mode mode, const AnalysisMap& analyses,
                 const juce::String& reference);
    void appendAutomatic(const juce::StringArray& paths, PlaybackQueue::Mode mode,
                         const AnalysisMap& analyses, const juce::String& reference);
    void reorderAutomatic(PlaybackQueue::Mode mode, const AnalysisMap& analyses, const juce::String& reference,
                          const juce::StringArray& listOrder = {});
    juce::var toJson() const;
    void restore(const juce::var& data);
    void replacePath(const juce::String& oldPath, const juce::String& newPath);
private:
    std::vector<QueueEntry> items;
    juce::int64 nextId = 1;
    int changes = 0;
};

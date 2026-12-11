#include "ListeningQueue.h"
#include <algorithm>

void ListeningQueue::add(const juce::String& path, bool playNext)
{
    if (path.isEmpty()) return;
    QueueEntry item { nextId++, path, true };
    if (playNext) items.insert(items.begin(), item); else items.push_back(item);
    ++changes;
}
bool ListeningQueue::remove(int index)
{
    if (index < 0 || index >= size()) return false;
    items.erase(items.begin() + index);
    ++changes;
    return true;
}
bool ListeningQueue::move(int from, int to)
{
    if (from < 0 || from >= size() || to < 0 || to >= size() || from == to) return false;
    const auto item = items[static_cast<size_t>(from)];
    items.erase(items.begin() + from);
    items.insert(items.begin() + to, item);
    // Al ordenar a mano, ese orden queda protegido del algoritmo automático.
    for (auto& entry : items) entry.manual = true;
    ++changes;
    return true;
}
bool ListeningQueue::take(QueueEntry& entry)
{
    if (items.empty()) return false;
    entry = items.front();
    items.erase(items.begin());
    ++changes;
    return true;
}
void ListeningQueue::returnToFront(const QueueEntry& entry)
{
    if (entry.path.isEmpty()) return;
    items.insert(items.begin(), entry);
    nextId = juce::jmax(nextId, entry.id + 1);
    ++changes;
}
void ListeningQueue::replace(const juce::StringArray& paths, PlaybackQueue::Mode mode,
    const AnalysisMap& analyses, const juce::String& reference)
{
    items.clear();
    ++changes;
    appendAutomatic(paths, mode, analyses, reference);
}
void ListeningQueue::appendAutomatic(const juce::StringArray& paths, PlaybackQueue::Mode mode,
    const AnalysisMap& analyses, const juce::String& reference)
{
    PlaybackQueue order;
    order.reset(paths);
    for (const auto& item : items) order.markSelected(item.path);
    order.markSelected(reference);
    for (const auto& path : order.preview(mode, reference, analyses))
        items.push_back({ nextId++, path, false });
    ++changes;
}
void ListeningQueue::reorderAutomatic(PlaybackQueue::Mode mode, const AnalysisMap& analyses,
    const juce::String& reference, const juce::StringArray& listOrder)
{
    juce::StringArray paths;
    std::vector<QueueEntry> automatic;
    for (const auto& item : items)
        if (!item.manual) { automatic.push_back(item); paths.add(item.path); }
    PlaybackQueue selector;
    selector.reset(paths);
    const auto ordered = selector.preview(mode, reference, analyses);
    std::stable_sort(automatic.begin(), automatic.end(), [&](const auto& a, const auto& b) {
        if (mode == PlaybackQueue::manual && !listOrder.isEmpty())
        {
            const int first = listOrder.indexOf(a.path), second = listOrder.indexOf(b.path);
            return (first < 0 ? listOrder.size() : first) < (second < 0 ? listOrder.size() : second);
        }
        return std::find(ordered.begin(), ordered.end(), a.path) < std::find(ordered.begin(), ordered.end(), b.path);
    });
    size_t index = 0;
    // Las posiciones elegidas por el usuario se mantienen, incluso "al final".
    for (auto& item : items) if (!item.manual) item = automatic[index++];
    ++changes;
}
juce::var ListeningQueue::toJson() const
{
    juce::Array<juce::var> result;
    for (const auto& item : items)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty("path", item.path);
        object->setProperty("manual", item.manual);
        result.add(juce::var(object));
    }
    return juce::var(result);
}
void ListeningQueue::restore(const juce::var& data)
{
    items.clear();
    if (const auto* array = data.getArray())
        for (const auto& value : *array)
            if (const auto* object = value.getDynamicObject())
            {
                const auto path = object->getProperty("path").toString();
                if (juce::File::isAbsolutePath(path))
                    items.push_back({ nextId++, path, static_cast<bool>(object->getProperty("manual")) });
            }
    ++changes;
}
void ListeningQueue::replacePath(const juce::String& oldPath, const juce::String& newPath)
{
    bool replaced = false;
    for (auto& item : items) if (item.path == oldPath) { item.path = newPath; replaced = true; }
    if (replaced) ++changes;
}

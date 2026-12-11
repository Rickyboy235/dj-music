#include "PersonalPlayer.h"

bool PersonalPlayer::takePlayable(Deck& target, QueueEntry& entry, bool allowRepeat)
{
    if (queue.size() == 0 && allowRepeat && repeat && !repeatPaths.isEmpty())
    {
        queue.replace(repeatPaths, order, analyses, repeatPaths.size() > 1 ? current : juce::String());
    }
    while (queue.take(entry))
        if (target.load(juce::File(entry.path)).wasOk()) return true;
    changed();
    return false;
}
bool PersonalPlayer::playNow(const juce::String& path)
{
    if (!loadPaused(path)) return false;
    for (int i = 0; i < queue.size(); ++i)
        if (queue.entries()[static_cast<size_t>(i)].path == path) { queue.remove(i); break; }
    playing = active().play();
    changed();
    return playing;
}
bool PersonalPlayer::loadPaused(const juce::String& path)
{
    // Validar antes de reemplazar la sesión permite rechazar archivos ausentes.
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(juce::File(path)));
    if (!reader || reader->lengthInSamples <= 0) return false;
    reader.reset();
    stop();
    if (active().load(juce::File(path)).failed()) return false;
    current = path;
    changed();
    return true;
}
bool PersonalPlayer::play()
{
    if (current.isEmpty()) return next();
    if (active().hasFinished() && !fading) return next();
    playing = active().play();
    if (fading) incoming().play();
    changed();
    return playing;
}
void PersonalPlayer::pause()
{
    active().pause();
    if (fading) incoming().pause();
    playing = false;
    changed();
}
void PersonalPlayer::stop()
{
    active().stop();
    incoming().stop();
    if (fading || prepared) queue.returnToFront(reserved);
    fading = prepared = playing = false;
    fadeProgress = 0.0f;
    mixer.setCrossfade(activeA ? 0.0f : 1.0f);
    changed();
}
bool PersonalPlayer::next()
{
    if (fading || prepared) { finishFade(); playing = active().play(); changed(); return playing; }
    active().stop();
    QueueEntry entry;
    if (!takePlayable(active(), entry, true)) { playing = false; changed(); return false; }
    current = entry.path;
    mixer.setCrossfade(activeA ? 0.0f : 1.0f);
    playing = active().play();
    changed();
    return playing;
}
void PersonalPlayer::enqueue(const juce::String& path, bool playNext)
{
    if (playNext && prepared && !fading)
    {
        // Una elección explícita aún puede sustituir la precarga que no empezó.
        queue.returnToFront(reserved);
        prepared = false;
    }
    queue.add(path, playNext);
    changed();
}
void PersonalPlayer::replacePath(const juce::String& oldPath, const juce::String& newPath)
{
    const auto reload = [&](Deck& deck) {
        const double seconds = deck.position();
        const bool wasPlaying = deck.isPlaying();
        if (deck.load(juce::File(newPath)).failed()) return false;
        deck.seek(seconds);
        if (wasPlaying) deck.play();
        return true;
    };
    if (current == oldPath && reload(active())) current = newPath;
    if ((prepared || fading) && reserved.path == oldPath && reload(incoming())) reserved.path = newPath;
    queue.replacePath(oldPath, newPath);
    for (int i = 0; i < repeatPaths.size(); ++i) if (repeatPaths[i] == oldPath) repeatPaths.set(i, newPath);
    changed();
}
void PersonalPlayer::finishFade()
{
    active().stop();
    activeA = !activeA;
    current = reserved.path;
    fading = prepared = false;
    fadeProgress = 0.0f;
    mixer.setCrossfade(activeA ? 0.0f : 1.0f);
    changed();
}
void PersonalPlayer::tick()
{
    if (!playing) return;
    if (fading)
    {
        fadeProgress = static_cast<float>(juce::jlimit(0.0, 1.0,
            (active().position() - fadeStart) / fadeLength));
        mixer.setCrossfade(activeA ? fadeProgress : 1.0f - fadeProgress);
        if (fadeProgress >= 1.0f || active().hasFinished()) finishFade();
        return;
    }
    if (active().hasFinished()) { next(); return; }
    const double remaining = duration() - position();
    if (fadeSeconds > 0.0 && remaining > 0.0 && remaining <= fadeSeconds
        && (prepared || queue.size() > 0 || (repeat && !repeatPaths.isEmpty())))
    {
        if (!prepared && takePlayable(incoming(), reserved, true))
        {
            prepared = true;
            fadeLength = juce::jmin(fadeSeconds, juce::jmin(duration() * 0.5, incoming().duration() * 0.5));
            changed();
        }
        if (prepared && remaining <= fadeLength && fadeLength > 0.001)
        {
            fadeStart = position();
            fadeLength = juce::jmin(fadeLength, duration() - fadeStart);
            fading = true;
            prepared = false;
            fadeProgress = 0.0f;
            incoming().play();
            changed();
        }
    }
}
juce::var PersonalPlayer::queueForPersistence() const
{
    auto copy = queue;
    if (fading || prepared) copy.returnToFront(reserved);
    return copy.toJson();
}
void PersonalPlayer::setEq(ThreeBandEQ::Band band, float db)
{
    const int index = static_cast<int>(band);
    if (index < 0 || index >= 3) return;
    eq[static_cast<size_t>(index)] = juce::jlimit(-12.0f, 12.0f, db);
    mixer.setEqA(band, db);
    mixer.setEqB(band, db);
    changed();
}

#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_cryptography/juce_cryptography.h>
#include <functional>
#include <vector>

struct StoredImport
{
    juce::File file;
    juce::String error, warning;
    bool reused = false;
    bool succeeded() const { return file.existsAsFile() && error.isEmpty(); }
};

// Solo crea copias propias: nunca mueve ni elimina el archivo de origen.
class ManagedLibrary
{
public:
    explicit ManagedLibrary(juce::File directory);
    const juce::File& directory() const { return root; }
    bool owns(const juce::File& file) const;
    StoredImport importFile(const juce::File& source, const std::function<bool()>& cancelled = [] { return false; });
    juce::var relativeReferences(const juce::StringArray& paths) const;
    juce::String resolveReference(const juce::String& path, const juce::var& references) const;
private:
    struct Record { juce::String hash, name; };
    juce::Result saveIndex() const;
    juce::File root;
    std::vector<Record> records;
};

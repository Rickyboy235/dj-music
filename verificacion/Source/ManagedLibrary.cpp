#include "ManagedLibrary.h"
#include <filesystem>
#include <array>

namespace
{
class CancellableFileStream final : public juce::InputStream
{
public:
    CancellableFileStream(juce::FileInputStream& stream, const std::function<bool()>& fn) : input(stream), cancelled(fn) {}
    juce::int64 getTotalLength() override { return input.getTotalLength(); }
    juce::int64 getPosition() override { return input.getPosition(); }
    bool setPosition(juce::int64 p) override { return input.setPosition(p); }
    bool isExhausted() override { return cancelled() || input.isExhausted(); }
    int read(void* data, int size) override { return cancelled() ? 0 : input.read(data, size); }
private:
    juce::FileInputStream& input;
    const std::function<bool()>& cancelled;
};

juce::Result fingerprint(const juce::File& file, const std::function<bool()>& cancelled, juce::String& value)
{
    const auto size = file.getSize();
    juce::FileInputStream input(file);
    if (!input.openedOk()) return input.getStatus();
    CancellableFileStream stream(input, cancelled);
    value = juce::SHA256(stream).toHexString();
    if (cancelled()) return juce::Result::fail("Importacion cancelada");
    if (input.getStatus().failed() || input.getPosition() != size || size != file.getSize())
        return juce::Result::fail("No se pudo leer el archivo completo. Comprueba el dispositivo de origen.");
    return juce::Result::ok();
}
}

ManagedLibrary::ManagedLibrary(juce::File directory) : root(std::move(directory))
{
    const auto document = juce::JSON::parse(root.getChildFile("catalog.json").loadFileAsString());
    if (const auto* array = document.getArray())
        for (const auto& entry : *array)
            if (const auto* item = entry.getDynamicObject())
            {
                const auto name = item->getProperty("name").toString();
                const auto hash = item->getProperty("hash").toString();
                // Los registros solo pueden apuntar a un archivo inmediato de esta carpeta.
                if (name.isNotEmpty() && name == juce::File::createLegalFileName(name)
                    && !name.containsAnyOf("/\\") && hash.length() == 64)
                    records.push_back({ hash, name });
            }
}
bool ManagedLibrary::owns(const juce::File& file) const
{
    return file.existsAsFile() && file.getParentDirectory() == root
        && !file.getFileName().startsWith(".import-") && file.getFileName() != "catalog.json";
}
// Conserva el nombre relativo junto a la ruta anterior para cambiar de dispositivo.
juce::var ManagedLibrary::relativeReferences(const juce::StringArray& paths) const
{
    juce::Array<juce::var> result;
    juce::StringArray seen;
    for (const auto& path : paths)
    {
        if (!juce::File::isAbsolutePath(path) || seen.contains(path)) continue;
        const juce::File file(path);
        if (file.getParentDirectory() != root) continue;
        auto* entry = new juce::DynamicObject();
        entry->setProperty("path", path);
        entry->setProperty("name", file.getFileName());
        result.add(juce::var(entry));
        seen.add(path);
    }
    return juce::var(result);
}
juce::String ManagedLibrary::resolveReference(const juce::String& path, const juce::var& references) const
{
    if (const auto* array = references.getArray())
        for (const auto& value : *array)
            if (const auto* entry = value.getDynamicObject())
                if (entry->getProperty("path").toString() == path)
                {
                    const auto name = entry->getProperty("name").toString();
                    if (name.isNotEmpty() && name != "." && name != ".." && !name.containsAnyOf("/\\")
                        && name == juce::File::createLegalFileName(name) && name != "catalog.json" && !name.startsWith(".import-"))
                        return root.getChildFile(name).getFullPathName();
                }
    return path;
}
juce::Result ManagedLibrary::saveIndex() const
{
    juce::Array<juce::var> data;
    for (const auto& record : records)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty("hash", record.hash);
        object->setProperty("name", record.name);
        data.add(juce::var(object));
    }
    return root.getChildFile("catalog.json").replaceWithText(juce::JSON::toString(juce::var(data)))
        ? juce::Result::ok() : juce::Result::fail("La copia existe, pero no se pudo guardar el indice de duplicados.");
}
StoredImport ManagedLibrary::importFile(const juce::File& source, const std::function<bool()>& cancelled)
{
    StoredImport result;
    if (cancelled()) { result.error = "Importacion cancelada"; return result; }
    if (!source.existsAsFile()) { result.error = "Archivo no disponible. Conecta el USB o disco de origen."; return result; }
    const auto created = root.createDirectory();
    if (created.failed()) { result.error = "No se pudo crear la carpeta de biblioteca: " + created.getErrorMessage(); return result; }
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(source));
    if (!reader || reader->lengthInSamples <= 0) { result.error = "El archivo no es audio compatible."; return result; }
    reader.reset();
    if (owns(source)) { result.file = source; result.reused = true; return result; }
    const auto expectedSize = source.getSize();
    const auto modified = source.getLastModificationTime();
    juce::String hash;
    const auto hashed = fingerprint(source, cancelled, hash);
    if (hashed.failed()) { result.error = hashed.getErrorMessage(); return result; }
    for (const auto& record : records)
        if (record.hash == hash)
        {
            const auto existing = root.getChildFile(record.name);
            juce::String actual;
            if (existing.existsAsFile() && existing.getSize() == expectedSize
                && fingerprint(existing, cancelled, actual).wasOk() && actual == hash)
            { result.file = existing; result.reused = true; return result; }
        }
    const auto temporary = root.getChildFile(".import-" + juce::Uuid().toString() + ".part");
    struct Cleanup { juce::File file; ~Cleanup() { file.deleteFile(); } } cleanup { temporary };
    {
        juce::FileInputStream input(source);
        juce::FileOutputStream output(temporary);
        if (!input.openedOk() || !output.openedOk())
        { result.error = "No se pudo iniciar la copia. Comprueba permisos y espacio libre."; return result; }
        std::array<char, 65536> buffer;
        juce::int64 copied = 0;
        while (copied < expectedSize && !cancelled())
        {
            const int count = input.read(buffer.data(), static_cast<int>(juce::jmin<juce::int64>(buffer.size(), expectedSize - copied)));
            if (count <= 0 || !output.write(buffer.data(), static_cast<size_t>(count))) break;
            copied += count;
        }
        output.flush();
        if (cancelled() || copied != expectedSize || input.getStatus().failed() || output.getStatus().failed())
        { result.error = cancelled() ? "Importacion cancelada" : "La copia no termino. Comprueba el USB y el espacio libre."; return result; }
    }
    juce::String copiedHash;
    if (source.getSize() != expectedSize || source.getLastModificationTime() != modified
        || fingerprint(temporary, cancelled, copiedHash).failed() || copiedHash != hash)
    { result.error = "La copia no coincide con el origen; no se agrego a la biblioteca."; return result; }
    // En Windows rename no reemplaza un destino existente. Reintentamos con otro nombre.
    for (int attempt = 0; attempt < 20; ++attempt)
    {
        const auto target = root.getNonexistentChildFile(
            juce::File::createLegalFileName(source.getFileNameWithoutExtension()), source.getFileExtension());
        std::error_code error;
        std::filesystem::rename(std::filesystem::path(temporary.getFullPathName().toWideCharPointer()),
            std::filesystem::path(target.getFullPathName().toWideCharPointer()), error);
        if (!error)
        {
            records.push_back({ hash, target.getFileName() });
            result.file = target;
            const auto saved = saveIndex();
            if (saved.failed()) result.warning = saved.getErrorMessage();
            return result;
        }
        if (!target.exists()) { result.error = "No se pudo guardar la copia final: " + juce::String(error.message()); return result; }
    }
    result.error = "No se encontro un nombre disponible para guardar el archivo.";
    return result;
}

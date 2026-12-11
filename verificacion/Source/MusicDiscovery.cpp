#include "MusicDiscovery.h"
#include <algorithm>
#include <mutex>
#include <set>
#include <array>

namespace
{
juce::var request(const juce::String& entity, const juce::String& query, juce::String& error,
                  const std::function<bool()>& cancelled)
{
    static std::mutex requestMutex;
    static double previousRequest = 0.0;
    const std::unique_lock<std::mutex> lock(requestMutex);
    const auto url = juce::URL("https://musicbrainz.org/ws/2/" + entity + "/")
        .withParameter("query", query).withParameter("fmt", "json").withParameter("limit", "50");
    for (int attempt = 0; attempt < 3; ++attempt)
    {
    const double delay = attempt == 0 ? 1100.0 : attempt == 1 ? 2500.0 : 5000.0;
    while (!cancelled() && juce::Time::getMillisecondCounterHiRes() - previousRequest < delay)
        juce::Thread::sleep(50);
    if (cancelled()) { error = "Busqueda cancelada"; return {}; }
    previousRequest = juce::Time::getMillisecondCounterHiRes();
    int status = 0;
    auto stream = url.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
        .withConnectionTimeoutMs(4000).withStatusCode(&status)
        .withExtraHeaders("User-Agent: DJMusicPrototype/0.1.0 (personal desktop music library)\r\nAccept: application/json\r\n"));
    if (!stream || status != 200)
    {
        if ((status == 0 || status == 429 || status == 503) && attempt < 2) continue;
        error = status == 0 ? "No se pudo conectar con MusicBrainz. Comprueba internet."
            : "Catalogo no disponible (HTTP " + juce::String(status) + "). Intenta mas tarde.";
        return {};
    }
    juce::MemoryBlock data;
    std::array<char, 8192> block;
    while (!cancelled())
    {
        const int count = stream->read(block.data(), static_cast<int>(block.size()));
        if (count <= 0) break;
        if (data.getSize() + static_cast<size_t>(count) > 2 * 1024 * 1024)
        { error = "La respuesta del catalogo es demasiado grande."; return {}; }
        data.append(block.data(), static_cast<size_t>(count));
    }
    if (cancelled()) { error = "Busqueda cancelada"; return {}; }
    error.clear();
    juce::var result;
    if (juce::JSON::parse(juce::String::fromUTF8(static_cast<const char*>(data.getData()), static_cast<int>(data.getSize())), result).failed()
        || !result.isObject()) error = "El catalogo devolvio una respuesta no valida.";
    return result;
    }
    error = "No se pudo consultar el catalogo.";
    return {};
}
juce::String property(const juce::var& value, const char* key)
{
    return value.getProperty(key, {}).toString();
}
bool alreadyKnown(const juce::String& title, const juce::String& artist, const std::vector<SongMetadata>& known)
{
    const auto song = MusicDiscovery::baseTitle(title), author = MusicDiscovery::normalize(artist);
    for (const auto& local : known)
        if (MusicDiscovery::baseTitle(local.title) == song)
        {
            const auto other = MusicDiscovery::normalize(local.artist);
            if (other.isEmpty() || author.contains(other) || other.contains(author)) return true;
        }
    return false;
}
}

juce::String MusicDiscovery::normalize(const juce::String& text)
{
    return text.toLowerCase().removeCharacters(" \t\r\n.,-_()[]{}'\"!?:;/\\");
}
juce::String MusicDiscovery::baseTitle(const juce::String& text)
{
    return normalize(text.upToFirstOccurrenceOf("(", false, false).upToFirstOccurrenceOf("[", false, false).trim());
}
juce::String MusicDiscovery::quoted(const juce::String& text)
{
    return "\"" + text.trim().substring(0, 120).replace("\\", "\\\\").replace("\"", "\\\"") + "\"";
}
bool MusicDiscovery::validId(const juce::String& id)
{
    return id.length() == 36 && id[8] == '-' && id[13] == '-' && id[18] == '-' && id[23] == '-'
        && id.removeCharacters("-").length() == 32 && id.removeCharacters("-").containsOnly("0123456789abcdefABCDEF");
}
SongMetadata MusicDiscovery::readMetadata(const juce::File& file)
{
    SongMetadata result;
    result.title = file.getFileNameWithoutExtension();
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(manager.createReaderFor(file));
    if (reader)
    {
        const auto first = [&](const juce::StringArray& names) {
            for (const auto& key : names)
            {
                const auto value = reader->metadataValues.getValue(key, {}).trim();
                if (value.isNotEmpty()) return value;
            }
            return juce::String();
        };
        const auto title = first({ "title", "Title", "TITLE", "INAM" });
        if (title.isNotEmpty()) result.title = title;
        result.artist = first({ "artist", "Artist", "ARTIST", "IART", "Author", "WM/AlbumArtist" });
        result.genre = first({ "genre", "Genre", "GENRE", "IGNR", "WM/Genre" });
    }
    if (result.artist.isEmpty() && result.title.contains(" - "))
    {
        result.artist = result.title.upToFirstOccurrenceOf(" - ", false, false).trim();
        result.title = result.title.fromFirstOccurrenceOf(" - ", false, false).trim();
    }
    return result;
}
std::vector<DiscoveredSong> MusicDiscovery::parseRecordings(const juce::var& json,
    const std::vector<SongMetadata>& known, const juce::String& reason)
{
    std::vector<DiscoveredSong> result;
    const auto recordings = json.getProperty("recordings", {});
    const auto* array = recordings.getArray();
    if (!array) return result;
    std::set<juce::String> unique;
    for (const auto& entry : *array)
    {
        DiscoveredSong song;
        song.title = property(entry, "title");
        const auto lowerTitle = song.title.toLowerCase();
        if (lowerTitle.contains("interview") || lowerTitle.contains("remix") || lowerTitle.contains(" rmx") || lowerTitle.contains(" rwrk")) continue;
        song.recordingId = property(entry, "id");
        const auto credits = entry.getProperty("artist-credit", {});
        if (const auto* artists = credits.getArray())
            for (const auto& artist : *artists)
            {
                auto name = property(artist.getProperty("artist", {}), "name");
                if (name.isEmpty()) name = property(artist, "name");
                if (name.isNotEmpty()) song.artist += (song.artist.isEmpty() ? "" : " & ") + name;
            }
        const auto key = baseTitle(song.title) + ":" + normalize(song.artist);
        if (normalize(song.artist) == "variousartists" || normalize(song.artist) == "unknown") continue;
        if (song.title.isEmpty() || song.artist.isEmpty() || !validId(song.recordingId)
            || alreadyKnown(song.title, song.artist, known) || !unique.insert(key).second) continue;
        song.reason = reason;
        result.push_back(song);
    }
    return result;
}

DiscoveryResult MusicDiscovery::search(const juce::String& artist, const juce::String& genre, bool otherArtists,
    const std::vector<SongMetadata>& known, const std::function<bool()>& cancelled)
{
    DiscoveryResult result;
    if ((!otherArtists && artist.trim().isEmpty()) || (otherArtists && genre.trim().isEmpty()))
    { result.error = otherArtists ? "Indica un genero para buscar otros artistas." : "Indica el nombre del artista."; return result; }
    if (otherArtists)
    {
        juce::String query = "tag:" + quoted(genre) + " AND status:official AND NOT secondarytype:live AND NOT secondarytype:remix";
        if (artist.isNotEmpty()) query += " AND NOT artistname:" + quoted(artist);
        const auto records = request("recording", query, result.error, cancelled);
        if (!result.error.isEmpty()) return result;
        const auto candidates = parseRecordings(records, known, "Etiqueta del titulo: " + genre);
        for (const auto& song : candidates)
        {
            if (artist.isNotEmpty() && normalize(song.artist).contains(normalize(artist))) continue;
            result.songs.push_back(song);
            if (result.songs.size() >= 15) break;
        }
        if (result.songs.empty()) result.error = "Sin titulos nuevos etiquetados con ese genero. Prueba otra etiqueta.";
        return result;
    }
    const auto artists = request("artist", "artist:" + quoted(artist), result.error, cancelled).getProperty("artists", {});
    if (!result.error.isEmpty()) return result;
    const auto* array = artists.getArray();
    if (!array) { result.error = "No se encontraron artistas en el catalogo."; return result; }
    int fetched = 0;
    std::set<juce::String> seen;
    for (const auto& entry : *array)
    {
        const auto name = property(entry, "name"), id = property(entry, "id");
        if (!validId(id) || name.isEmpty()) continue;
        if (normalize(name) != normalize(artist)) continue;
        const auto records = request("recording", "arid:" + id
            + " AND status:official AND NOT secondarytype:live AND NOT secondarytype:remix", result.error, cancelled);
        if (!result.error.isEmpty())
        {
            if (result.songs.empty()) return result;
            result.notice = "Resultados parciales: el catalogo no respondio a todas las consultas.";
            result.error.clear();
            break;
        }
        const auto candidates = parseRecordings(records, known, "Otra cancion de " + name);
        int added = 0;
        for (const auto& song : candidates)
        {
            const auto key = baseTitle(song.title) + ":" + normalize(song.artist);
            if (seen.insert(key).second) { result.songs.push_back(song); ++added; }
            if (result.songs.size() >= 15) break;
        }
        if (++fetched >= 1 || result.songs.size() >= 15) break;
    }
    if (result.songs.empty()) result.error = "Sin titulos nuevos para esos datos. Prueba otro artista o genero.";
    return result;
}

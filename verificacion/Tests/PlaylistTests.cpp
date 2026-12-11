#include "Playlist.h"
#include <iostream>
#include <stdexcept>

int runPlaylistTests(const juce::File& folder)
{
    int checks = 0;
    const auto expect = [&](bool success, const char* message) {
        if (!success) throw std::runtime_error(message);
        ++checks; std::cout << "OK: " << message << std::endl;
    };
    const auto audio = folder.getChildFile("shared-song.dat");
    audio.replaceWithText("Contenido que pertenece a varias listas");
    const auto path = audio.getFullPathName();
    std::vector<Playlist> lists { { "Favoritas", {path,"segunda","tercera","cuarta"} }, { "Fiesta", {path} } };
    expect(PlaylistEdits::rename(lists,0,"  Viaje  ").wasOk() && lists[0].name == "Viaje" && lists[0].tracks.size() == 4,
        "Renombrar conserva todas las canciones y limpia espacios exteriores");
    expect(PlaylistEdits::rename(lists,0,"FIESTA").failed() && lists[0].name == "Viaje",
        "Un nombre duplicado se rechaza sin modificar la lista");
    expect(PlaylistEdits::rename(lists,0,"   ").failed() && PlaylistEdits::rename(lists,99,"Otra").failed(),
        "Renombrar rechaza nombres vacios y selecciones inexistentes");
    expect(PlaylistEdits::rename(lists,0,"VIAJE").wasOk(), "Se puede cambiar solo las mayusculas del nombre actual");
    expect(PlaylistEdits::removeTracks(lists,0,{path,"tercera"}) == 2 && lists[0].tracks == juce::StringArray({"segunda","cuarta"}),
        "Quitar varias canciones no consecutivas conserva el orden de las restantes");
    expect(lists[1].tracks.contains(path) && audio.loadFileAsString() == "Contenido que pertenece a varias listas",
        "Quitar una cancion conserva el archivo y su referencia en otra lista");
    expect(PlaylistEdits::removeTracks(lists,0,{"ausente"}) == 0 && PlaylistEdits::removeTracks(lists,-1,{path}) == 0,
        "Quitar canciones ausentes o con seleccion invalida no modifica listas");
    expect(PlaylistEdits::erase(lists,0) && lists.size() == 1 && lists[0].name == "Fiesta" && lists[0].tracks.contains(path),
        "Eliminar una lista conserva la lista vecina y sus canciones compartidas");
    expect(PlaylistEdits::erase(lists,0) && lists.empty() && audio.existsAsFile(),
        "Eliminar la ultima lista deja la biblioteca vacia y conserva los archivos de audio");
    expect(!PlaylistEdits::erase(lists,0) && PlaylistEdits::validateName(lists,"Fiesta").wasOk(),
        "Un nombre de lista eliminada puede reutilizarse");
    return checks;
}

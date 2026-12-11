# Cambiar nombres y quitar contenido

Las acciones aparecen arriba de la biblioteca en ambos modos.

- **Renombrar lista:** selecciona una lista en el desplegable, escribe el nombre
  nuevo en el campo superior y pulsa «Renombrar lista». El nombre no puede estar
  vacío ni coincidir con otra lista, aunque se cambien las mayúsculas.
- **Eliminar lista:** selecciona la lista, pulsa «Eliminar lista» y confirma.
  Puedes cancelar. Se elimina la lista completa con sus referencias; sus archivos
  de música se conservan. Si eliminas la última lista, puedes crear otra con el
  campo superior y «Crear lista». La biblioteca vacía se conserva al reiniciar.
- **Quitar canciones:** selecciona las canciones de la biblioteca y pulsa
  «Quitar canciones». Usa Ctrl+clic para escoger varias o Mayús+clic para un rango.
  Se quitan de la lista seleccionada; se conservan los archivos y las referencias
  que tengan en otras listas. Puedes agregarlas de nuevo con «Agregar música».

Las listas se guardan en `library.json` usando el formato que ya tenía el proyecto.
La cola personal es independiente: quitar canciones o listas conserva la cola
actual y la canción cargada en los reproductores. Para retirar entradas de la
cola, usa «Quitar» en el apartado «En cola». Las próximas selecciones automáticas
del modo DJ y sus recomendaciones se recalculan con el contenido de la lista.

Mientras se importan archivos o hay un diálogo de archivos abierto, los botones
de edición quedan desactivados para conservar la lista de destino de la importación.

Para estudiar el cambio:

- `Source/Playlist.h`: datos de una lista y operaciones sobre sus referencias.
- `Source/PlaylistEditing.cpp`: botones, confirmación, refresco y guardado.
- `Source/MainComponent.cpp`: distribución, selección múltiple y carga de listas.
- `Tests/PlaylistTests.cpp`: nombres inválidos, selección múltiple, canciones
  compartidas, conservación de archivos y eliminación de la última lista.

El código anterior está en `respaldo-espacial-v7`.

Verificación: compilación Debug x64 correcta y 169 comprobaciones automáticas
aprobadas. Con datos temporales se comprobó además el renombrado desde la ventana,
su guardado en `library.json`, la cancelación del diálogo de eliminación y el
arranque con una biblioteca vacía. Las listas habituales del usuario se conservaron.

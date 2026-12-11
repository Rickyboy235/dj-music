# Biblioteca propia y descubrimiento de títulos

## Importación independiente del USB

**Agregar música** ahora copia el archivo a una carpeta propia antes de incluirlo
en la lista. En Windows se utiliza la carpeta Música del usuario, dentro de
`DJ Music/Biblioteca`. La ruta real aparece bajo el título de la ventana y el botón
**Carpeta** permite abrirla.

La carpeta se crea para el usuario del equipo actual. La copia se realiza en
segundo plano y se comprueba su contenido antes de agregarla. Espera a que termine
la importación antes de retirar el USB o disco de origen.

- El original no se mueve ni se elimina.
- El mismo contenido con otro nombre reutiliza una copia existente.
- Archivos diferentes con el mismo nombre se guardan con nombres diferentes.
- Una copia incompleta no se agrega a la lista y se limpia el archivo temporal.
- Si faltan permisos, espacio o el dispositivo se desconecta durante la copia,
  la aplicación informa el problema.

Los archivos copiados mantienen el formato y las etiquetas originales. No se
reconvierten ni se comprimen al importar.

## Canciones importadas con versiones anteriores

Las importaciones antiguas todavía pueden apuntar al USB. Conecta el dispositivo
original y pulsa **Conservar anteriores**. Esta opción busca las referencias en
las listas, la cola y la escucha personal, crea las copias disponibles y actualiza
las rutas para utilizarlas.

Si una canción ya está cargada, se intenta mantener su posición y su estado de
reproducción al cambiar a la copia. Las canciones cuyo origen no está disponible
no pueden recuperarse hasta volver a conectar ese dispositivo.

## Otro equipo y nube

Crear una carpeta en otra PC no transfiere por sí solo las canciones. Para usar la
biblioteca en otro equipo necesitas la aplicación y transferir tanto los archivos
como los datos de listas/cola, o implementar una sincronización en nube.

- Los audios y `catalog.json` están en la carpeta Biblioteca mostrada en pantalla.
- Las listas y la escucha personal se guardan en los datos de usuario de DJMusic:
  `library.json` y `personal.json`. En Windows normalmente están dentro de
  `%APPDATA%/DJMusic`.
- Para copias propias se guarda también el nombre relativo. Al trasladar la
  biblioteca y esos datos, las rutas se pueden resolver con la carpeta del nuevo
  usuario, aunque la ruta absoluta anterior fuera diferente.
- `analysis.json` es una caché; si no corresponde al equipo/archivo, puede
  recalcularse con **Analizar lista**.

Todavía no hay cuenta, carga de archivos a una nube ni sincronización entre
dispositivos. No se ha enviado audio a ningún servicio. Una etapa de nube requerirá
elegir proveedor, conectar la cuenta y definir qué archivos mantener descargados
para escuchar sin internet. La distribución/instalación de la app en otros equipos
también se preparará aparte de esta versión de desarrollo.

## Sugerencias de canciones externas

En el selector lateral de cualquiera de los dos modos elige **Descubrir títulos**.

1. Escribe un artista o pulsa **Usar canción** para leer los datos del archivo
   seleccionado; si no hay selección se utiliza la canción actual.
2. Corrige el artista o género si las etiquetas están incompletas. Como ayuda,
   también se reconoce el patrón de nombre `Artista - Título`.
3. Elige **Otras canciones del artista**, o **Otros artistas del género**.
4. Pulsa **Buscar en internet**.
5. Selecciona un resultado y usa **Ver ficha del título** para abrir la información
   pública de la grabación.

Se consulta MusicBrainz para obtener títulos y artistas. El género se compara con
las etiquetas del propio título en el catálogo. Es información colaborativa: puede
faltar o contener clasificaciones amplias, por lo que puedes probar otra etiqueta.

Se descartan canciones identificadas como ya importadas según título y artista,
versiones repetidas, entrevistas, remixes reconocibles y entradas genéricas de
Various Artists. Si un archivo no tiene datos identificables, no se puede garantizar
que el catálogo sepa que ya lo tienes.

Estos resultados no son archivos de audio descargados ni se agregan como canciones
reproducibles a la cola. Puedes consultar sus fichas, conseguir el audio en una
fuente autorizada e importarlo después. La búsqueda requiere internet; la biblioteca
copiada sigue funcionando sin conexión.

Los errores temporales del catálogo se reintentan con espera. No se hace más de
una solicitud por segundo. Si falla una búsqueda, se muestra el problema y se
conservan los resultados que ya estaban visibles.

Documentación del proveedor:
[MusicBrainz API](https://musicbrainz.org/doc/MusicBrainz_API) y
[campos de búsqueda](https://musicbrainz.org/doc/MusicBrainz_API/Search).

## Código y comprobaciones

| Archivo | Responsabilidad |
| --- | --- |
| `Source/ManagedLibrary.*` | Copia, verificación de contenido, duplicados y referencias relativas |
| `Source/StorageSession.cpp` | Importación en segundo plano y conservación de rutas antiguas |
| `Source/MusicDiscovery.*` | Etiquetas locales, consultas públicas y filtrado del catálogo |
| `Source/DiscoveryPanel.*` | Formulario y resultados de títulos externos |
| `Source/DiscoverySession.cpp` | Conexión entre la pantalla y el trabajo en segundo plano |
| `Tests/LibraryTests.cpp` | Copias, origen ausente, colisiones, cancelación, traslado y catálogo |

También cambian las clases de reproducción/cola para poder sustituir una ruta
antigua por su copia y mantener sus referencias. La versión anterior está
respaldada en `respaldo-modos-v5` con `Source`, `Tests` y `CMakeLists.txt`.

Para compilar y ejecutar las pruebas locales, cierra la app y ejecuta:

```powershell
& '.\verificacion\Compilar.ps1' -Pruebas
```

Las pruebas locales no requieren internet. La prueba opcional de consulta real
utiliza los datos públicos Daft Punk/electronic:

```powershell
& '.\verificacion\build\DJMusicTests_artefacts\Debug\DJMusicTests.exe' --live-discovery
```

La prueba visual utiliza una biblioteca temporal dentro de `build`, mediante
`DJMUSIC_DATA_DIR`, para no tocar las canciones y listas habituales.

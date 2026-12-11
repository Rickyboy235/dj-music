# Copia de comprobación de DJ Music

Esta carpeta contiene la aplicación musical y su modo DJ con reproductores A/B.
La primera versión, con un reproductor, está en `respaldo-biblioteca-v1`.
Consulta `MODO_DJ.md` para aprender qué cambió y cómo probarlo.
La etapa de ecualización se explica en `ECUALIZADOR.md`. La versión anterior al
ecualizador está respaldada en `respaldo-dj-v2`.
La selección aleatoria, las recomendaciones y la continuación se explican en
`SELECCION_MUSICAL.md`. La versión previa a estas funciones está en `respaldo-eq-v3`.
La aplicación ahora separa Modo personal y Modo DJ. Consulta `MODOS_Y_COLA.md` para
la cola editable, su guardado y el fundido automático por segundos. El respaldo
previo a esa separación está en `respaldo-seleccion-v4`.
La importación ahora crea copias propias y existe un apartado de títulos externos.
Consulta `BIBLIOTECA_Y_DESCUBRIMIENTO.md`. El respaldo anterior es `respaldo-modos-v5`.
La experiencia binaural con controles por plato y la grabación/exportación WAV/FLAC
se explican en `ESPACIAL_Y_GRABACION.md`. El respaldo previo es `respaldo-biblioteca-v6`.
Para renombrar y eliminar listas, o quitar varias canciones de una lista, consulta
`GESTION_DE_LISTAS.md`. El respaldo previo a esa edición es `respaldo-espacial-v7`.
El primer punto de la siguiente etapa añade filtro, eco y reverberación independientes
para A, B y el modo personal. Consulta `EFECTOS_DE_MEZCLA.md`; el respaldo previo
es `respaldo-listas-v8`.
El segundo punto añade transiciones DJ, fundido por segundos o golpes y sincronización
de BPM. Consulta `TRANSICIONES_Y_SYNC.md`; el respaldo previo a esta etapa es
`respaldo-efectos-v9`.

## Correcciones respecto al código inicial

- En CMake: `LANGUAGES C CXX`, porque JUCE necesita ambos compiladores.
- En Main.cpp: `const juce::String` como tipo devuelto por
  `getApplicationName()` y `getApplicationVersion()`, conforme a la interfaz de JUCE.
- Se utiliza información de depuración incrustada (`Embedded`, opción `/Z7`)
  para evitar el error C1902 observado durante la prueba con información PDB.
- Se omite `juce::juce_recommended_config_flags`, que reintroducía `/Zi`.
- Para este equipo se utiliza el generador `Visual Studio 18 2026`.
- La compilación se ejecuta con un solo trabajador y sin reutilizar nodos de MSBuild;
  el primer intento de compilación paralela dejó de avanzar.

## Archivos para estudiar

- `CMakeLists.txt`: configuración y dependencias.
- `Source/Main.cpp`: entrada de la aplicación y ventana.
- `Source/MainComponent.h`: declaraciones y datos.
- `Source/MainComponent.cpp`: interfaz, listas, reproducción y almacenamiento.
- `Source/Deck.h` y `.cpp`: reproductor independiente.
- `Source/DJMixer.h` y `.cpp`: mezcla A/B, volúmenes y crossfader.
- `Source/DeckPanel.h` y `.cpp`: controles visuales de cada reproductor.
- `Source/ThreeBandEQ.h` y `.cpp`: filtros de graves, medios y agudos.
- `Tests/AudioTests.cpp`: comprobaciones automáticas del motor.
- `Source/PlaybackQueue.*` y `Source/MusicAnalysis.*`: selección y análisis musical.
- `Source/Session.cpp` y `Source/RecommendationPanel.*`: integración y sugerencias.
- `Tests/SelectionTests.cpp`: pruebas de la cola y del análisis.
- `Source/DJTransitions.*`, `Source/BeatSync.h` y `Source/CrossfadeRamp.h`:
  sincronización, entrada programada y curvas de fundido.
- `Source/TransitionsPanel.*` y `Source/TransitionSession.cpp`: controles del
  panel de transiciones y persistencia de sus ajustes.

## Cómo repetir la compilación

Desde PowerShell, en la carpeta principal del proyecto:

```powershell
& '.\verificacion\Compilar.ps1'
```

Para compilar y ejecutar también las pruebas:

```powershell
& '.\verificacion\Compilar.ps1' -Pruebas
```

El script utiliza las herramientas de Visual Studio instaladas, aunque no estén
en PATH. Está preparado para Visual Studio Build Tools 2026.

## Cómo abrir la aplicación compilada

```powershell
& '.\verificacion\build\DJMusic_artefacts\Debug\DJ Music.exe'
```

La carpeta `JUCE` contiene la dependencia descargada, y `build` los archivos
generados. No es necesario copiar esas carpetas al recrear el proyecto para aprender.

## Alcance de la comprobación

Resultado: compilación Debug x64 completada con código de salida 0 el 2 de
diciembre de 2026. Se generó `build/DJMusic_artefacts/Debug/DJ Music.exe`.
Herramientas: MSVC 19.52.37029.0, CMake 4.3.1-msvc1 y Windows SDK 10.0.26100.0.

Modo DJ con EQ y selección: compilación Debug x64 correcta y 70 comprobaciones de
audio y selección aprobadas.
Actualización del 3 de diciembre de 2026: separación de modos, cola editable y
fundido personal compilados, con 95 comprobaciones aprobadas. Consulta
`MODOS_Y_COLA.md` para el alcance actual y lo que sigue pendiente.
También se abrió la ventana y se verificaron los controles A/B, el movimiento del
crossfader y el mensaje al intentar cargar sin seleccionar una canción.
También se comprobó modificar graves de A sin cambiar B y restablecer el EQ.
La etapa espacial y de grabación pasó 159 comprobaciones automáticas. Se probó
grabar y exportar a FLAC desde la interfaz con una biblioteca temporal; el detalle
está en `ESPACIAL_Y_GRABACION.md`.
La etapa de efectos pasó 193 comprobaciones. La etapa de transiciones y Sync DJ
compila en Debug x64 y todas sus pruebas automáticas pasan, incluyendo el análisis
de rejilla, el ajuste de velocidad, la entrada al siguiente golpe, el fundido
lineal/equal-power y la cancelación.
Las pruebas automáticas procesan audio en memoria, sin usar los altavoces.
La escucha de canciones propias y la interacción completa con las listas deben
comprobarse manualmente siguiendo `MODO_DJ.md`.

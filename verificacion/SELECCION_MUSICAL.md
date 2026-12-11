# Etapa 4: reproducción aleatoria y recomendaciones

## Cómo probarlo con tu música

1. Abre tu lista habitual.
2. Elige **Aleatorio** y pulsa **Siguiente** para empezar sin elegir una canción.
3. **Continuar al terminar** se activa al seleccionar Aleatorio o Inteligente.
   Puedes desmarcarlo para detener la reproducción al finalizar la canción.
4. Pulsa **Analizar lista**, o selecciona **Inteligente** para iniciar el análisis.
5. Carga una canción en A o B. Las recomendaciones comparan las otras canciones
   con la del lado hacia el que apunta el crossfader.
6. Selecciona una recomendación y pulsa **Cargar en A** o **Cargar en B**.

El análisis trabaja en segundo plano. Puedes seguir usando los reproductores.
Los resultados se guardan localmente para no repetir el trabajo al abrir la app.

## Los tres modos

| Modo | Botón Siguiente | Al terminar |
| --- | --- | --- |
| Manual | Elige la siguiente selección disponible en orden de lista | No avanza solo |
| Aleatorio | Elige según una cola barajada | Avanza si Continuar está marcado |
| Inteligente | Prioriza ritmo y nivel aproximados más cercanos | Avanza si Continuar está marcado |

No hay repeticiones automáticas dentro de una vuelta. Cargar una canción
manualmente también la retira de la cola de esa vuelta. Al recorrer la lista,
**Siguiente** o la reproducción continua comienzan otra vuelta, evitando repetir
inmediatamente la última canción cuando hay una alternativa. Con una sola canción,
la reproducción continua vuelve a reproducirla.

Cambiar de lista o de modo, o agregar archivos, reconstruye la cola.
La aplicación omite archivos ausentes o que no puede reproducir.

## A y B

**Siguiente** carga y reproduce en el lado dominante del crossfader: A a la
izquierda o en el centro; B a la derecha. Al terminar una canción, la continuación
se aplica a ese mismo lado. No reemplaza automáticamente la canción del otro
reproductor que siga sonando. Pausar o detener desarma la continuación de ese deck;
al pulsar Reproducir, vuelve a habilitarse si el modo y la casilla lo permiten.

Esta etapa automatiza la selección y el avance al finalizar. No sincroniza BPM,
no mueve el crossfader y no crea todavía una transición automática entre A y B.

## Qué significan las recomendaciones

Se analizan hasta 90 segundos de cada archivo, omitiendo como máximo los primeros
cinco segundos para reducir el efecto de una introducción silenciosa.

- **BPM aproximados:** se buscan ataques repetidos de energía entre 70 y 180 BPM.
  El algoritmo puede confundir un ritmo con su mitad o su doble, y funciona peor
  con música sin percusión clara, tempo variable o introducciones largas.
- **Nivel dB RMS:** amplitud media de la muestra analizada. No es una medición de
  sonoridad perceptual LUFS ni una clasificación artística de energía.
- Se priorizan diferencias pequeñas de ritmo y nivel. Si no hay ritmo fiable,
  se compara solo el nivel y se indica **Ritmo no estimado**.
- Si no hay análisis comparable, el modo inteligente utiliza selección aleatoria
  y lo indica en el panel. No se inventan BPM ni puntuaciones de compatibilidad.

No se analiza todavía tonalidad, género ni estructura musical. Las sugerencias son
una ayuda para probar combinaciones, no una garantía de que la mezcla suene bien.

## Qué cambió en el código

| Archivo | Función |
| --- | --- |
| `Source/MusicAnalysis.h` y `.cpp` | Lectura del archivo, estimación de BPM, RMS y huella de tamaño/fecha |
| `Source/PlaybackQueue.h` y `.cpp` | Cola sin repeticiones y orden de recomendaciones |
| `Source/RecommendationPanel.h` y `.cpp` | Recomendaciones, botones de carga y próximas selecciones |
| `Source/Session.cpp` | Conecta cola, análisis en segundo plano, caché y reproducción |
| `Source/MainComponent.h` y `.cpp` | Controles de modo y continuación |
| `Source/Deck.h` y `Source/DeckPanel.*` | Detección de final y eventos de reproducir/pausar/detener |
| `Tests/SelectionTests.cpp` | Pruebas del analizador y de la selección |

También cambian `CMakeLists.txt`, `Source/Main.cpp` y `Tests/AudioTests.cpp`.
Si recreas el proyecto, copia esos archivos junto con todos los de `Source`.

La biblioteca mantiene `library.json`. El análisis usa `analysis.json` en la misma
carpeta de datos. Una canción modificada invalida su análisis por tamaño y fecha.
La cola y el modo no se conservan al cerrar: cada sesión empieza en Manual.

La versión anterior está respaldada en `respaldo-eq-v3`, incluyendo `Source`,
`Tests` y `CMakeLists.txt`, para poder retirar esta etapa sin cambiar las listas.

## Compilar y verificar

Cierra DJ Music antes de recompilar. Desde la carpeta principal:

```powershell
& '.\verificacion\Compilar.ps1' -Pruebas
& '.\verificacion\build\DJMusic_artefacts\Debug\DJ Music.exe'
```

La compilación y las 70 comprobaciones de audio y selección pasaron. Entre ellas:
cola vacía, una canción, duplicados, orden aleatorio estable, no repetición,
ranking, ausencia de análisis, pulsos conocidos de 90/120 BPM, silencio,
cancelación, archivo modificado y detección del final natural.

Además se probó la interfaz con una biblioteca temporal: análisis real de tres
archivos, recomendación de otro pulso de 120 BPM y avance automático desde el
primero hacia ese archivo. Los tonos se probaron con volumen general a cero.
Se comprobó también que Detener no avanzara a otra canción, que una recomendación
se cargara en B y que, al reabrir la biblioteca temporal, aparecieran las
recomendaciones desde la caché sin volver a pulsar Analizar lista.

Las pruebas de interfaz utilizan la variable de entorno opcional
`DJMUSIC_DATA_DIR` con una ruta absoluta dentro de `build/ui-session-test`.
Al abrir normalmente la aplicación, se usan tus datos habituales. La variable
solo se configuró en el proceso de prueba; no se cambió la configuración del sistema.

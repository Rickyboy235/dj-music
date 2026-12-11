# Etapa 2: reproductores A/B y crossfader

## Qué puedes hacer

Cargar una canción en A y otra en B, reproducirlas al mismo tiempo, controlar
cada una por separado y pasar suavemente entre ambas con el crossfader.

La biblioteca conserva el mismo formato JSON y la misma ubicación de guardado.
No necesitas convertir tus listas de la primera versión.

## Cómo probarlo

1. Abre la aplicación compilada.
2. Elige tu lista y selecciona una canción.
3. En A, pulsa **Cargar seleccion** y después **Reproducir**.
4. Selecciona otra canción y pulsa **Cargar seleccion** en B.
5. Pulsa **Reproducir** en B. El crossfader comienza a la izquierda, así que al
   principio escucharás A, aunque B también estará avanzando.
6. Mueve el crossfader: izquierda = A; centro = mezcla; derecha = B.
7. Prueba pausar A mientras B continúa y después reanudar A.
8. Prueba los volúmenes de cada reproductor y el volumen general.

Los botones de reproducción se habilitan después de cargar una canción.
**Cargar seleccion** deja la canción preparada y detenida al inicio.
**Pausar** conserva la posición; **Detener** vuelve al inicio.
El doble clic en una canción la carga y reproduce en A. Para escucharla debes
tener el crossfader hacia A o en una posición intermedia.
Un doble clic en el crossfader lo devuelve al centro.

## Archivos para copiar si recreas el proyecto

La ruta de referencia es esta misma carpeta `verificacion`.

Archivos actualizados:

- `CMakeLists.txt`
- `Source/Main.cpp`
- `Source/MainComponent.h`
- `Source/MainComponent.cpp`

Archivos nuevos:

- `Source/Deck.h` y `Source/Deck.cpp`
- `Source/DJMixer.h` y `Source/DJMixer.cpp`
- `Source/DeckPanel.h` y `Source/DeckPanel.cpp`

Para repetir las comprobaciones automáticas, copia también `Tests/AudioTests.cpp`
y utiliza `Compilar.ps1 -Pruebas`. Para construir solamente la aplicación, las
pruebas son opcionales y CMake tiene esa opción desactivada por defecto.

Conserva las carpetas y los nombres exactamente como aparecen. No añadas
`Main.cpp` del respaldo al proyecto: habría dos puntos de entrada.

## Cómo está organizado el código

| Clase | Responsabilidad |
| --- | --- |
| `MainComponent` | Biblioteca, listas, selección de canciones y organización de la pantalla |
| `Deck` | Abrir archivos, leer audio, reproducir, pausar y detener una canción |
| `DeckPanel` | Mostrar los botones y el volumen de un Deck |
| `DJMixer` | Recibir el audio de A/B y calcular la salida estéreo |

`MainComponent` tiene dos objetos de la misma clase: `deckA` y `deckB`.
Cada uno conserva su estado, por eso pausar A no detiene B.

El recorrido del sonido es:

```text
Deck A -----\
             DJMixer -> dispositivo de audio
Deck B -----/
```

Para una posición del crossfader `x`, entre cero y uno:

```cpp
salida = volumenGeneral * (
    audioA * volumenA * (1.0f - x)
    + audioB * volumenB * x);
```

Los valores cambian con una rampa de 20 ms para evitar saltos bruscos de volumen.
La interfaz comunica sus ajustes al motor con `std::atomic<float>`; el hilo de
audio lee esos valores. Los buffers temporales se reservan al preparar el audio.
Si llega un bloque mayor, el mezclador lo procesa por partes sin redimensionarlos.

Esta primera mezcla usa un crossfader lineal. Con canciones diferentes puede
percibirse una bajada de energía en el centro; es el comportamiento de esta curva.
La siguiente etapa ya añade ecualizador: consulta `ECUALIZADOR.md` y añade también
los archivos `Source/ThreeBandEQ.h` y `Source/ThreeBandEQ.cpp` al copiar el proyecto
actual. No incluye todavía sincronización de BPM, efectos ni grabación.

## Verificaciones realizadas

Compilación Debug x64 completada con MSVC y Visual Studio Build Tools 2026.
La etapa inicial de mezcla pasó 23 comprobaciones. Con el ecualizador se ejecutan
44 comprobaciones, todas aprobadas. Las comprobaciones originales incluyen:

- Extremos y centro del crossfader, suavizado, volúmenes y silencio.
- Suma de señales a nivel máximo sin sobrepasar el rango por la mezcla lineal.
- Bloques mayores que el tamaño previsto y respeto de la región de salida.
- Reinicio del mezclador con otra frecuencia de muestreo.
- Archivos WAV estéreo de 44.1 kHz y mono de 48 kHz.
- Avance de A/B, pausa independiente, reanudación y retorno al inicio.
- Archivos ausentes o inválidos conservando la carga anterior.
- Reemplazo de canciones y detención de ambos reproductores.

También se abrió la ventana, se revisó la distribución de controles, se movió el
crossfader al centro y se comprobó la carga sin selección. La reproducción de
canciones mediante todos los botones queda cubierta por la prueba manual anterior.

Las pruebas dejan sus WAV dentro de `build/audio-test-...`. No modifican la
biblioteca musical ni reproducen esos tonos por los altavoces.

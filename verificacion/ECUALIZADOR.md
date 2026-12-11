# Etapa 3: ecualizador independiente para A y B

Cada reproductor tiene controles de graves, medios y agudos, desde -12 dB hasta
+12 dB. En 0 dB la banda mantiene su nivel original. El botón **Restablecer EQ**
devuelve las tres bandas de ese reproductor a cero. Un doble clic sobre un
control devuelve solamente esa banda a cero.

## Cómo probarlo

1. Carga una canción en A y reprodúcela, con el crossfader a la izquierda.
2. Baja los graves a -12 dB: deberían reducirse los bajos y el cuerpo del bombo.
3. Restablece el EQ y prueba los medios y los agudos por separado.
4. Reproduce otra canción en B y lleva el crossfader a la derecha.
5. Cambia el EQ de A: B debe seguir sonando igual. Después prueba el EQ de B.
6. Lleva el crossfader al centro para escuchar ambas con sus ajustes respectivos.

Para una transición puedes reducir los graves de A mientras introduces los de B.
Los controles reducen o refuerzan bandas amplias; -12 dB no equivale a eliminarlas
por completo. Los instrumentos comparten frecuencias y no se separan en pistas.

Si aparece **Nivel alto: baja volumen**, reduce el volumen general, el del
reproductor o el refuerzo del EQ. El indicador detecta muestras que sobrepasan el
rango de salida; no es un limitador ni corrige automáticamente la distorsión.
Se mantiene visible unos dos segundos tras detectar un exceso de nivel.

Los ajustes de EQ empiezan en cero al abrir la aplicación; todavía no se guardan
como presets ni por canción. Las listas conservan su guardado habitual.

## Archivos

Nuevos: `Source/ThreeBandEQ.h` y `Source/ThreeBandEQ.cpp`.

Actualizados: `CMakeLists.txt`, `Source/Main.cpp`, `Source/MainComponent.h` y `.cpp`,
`Source/DeckPanel.h` y `.cpp`, `Source/DJMixer.h` y `.cpp`, y `Tests/AudioTests.cpp`.
La copia previa al EQ está en `respaldo-dj-v2`.

Para recompilar y ejecutar las pruebas, cierra DJ Music y ejecuta desde la carpeta
principal del proyecto:

```powershell
& '.\verificacion\Compilar.ps1' -Pruebas
```

Para abrirlo:

```powershell
& '.\verificacion\build\DJMusic_artefacts\Debug\DJ Music.exe'
```

## Cómo funciona el código

```text
Deck A -> EQ de A -> volumen y peso de A --\
                                           suma -> volumen general -> salida
Deck B -> EQ de B -> volumen y peso de B --/
```

`ThreeBandEQ` contiene tres filtros en serie por canal. Cada canal tiene su propia
memoria para que el sonido izquierdo no se mezcle con el derecho. `DJMixer` posee
dos ecualizadores independientes y los aplica antes de sumar los reproductores.

| Banda | Filtro | Referencia |
| --- | --- | --- |
| Graves | Estantería baja (low shelf) | 250 Hz |
| Medios | Campana (peak) | 1000 Hz, Q 0.8 |
| Agudos | Estantería alta (high shelf) | 4000 Hz |

Las frecuencias son referencias de filtros con pendientes graduales, no fronteras
que separen de golpe cada zona del espectro.

La interfaz transmite dB con valores atómicos. Solo el hilo de audio modifica
los filtros. Sus ganancias cambian mediante rampas de 20 ms y se actualizan los
coeficientes cada 32 muestras, cuando hace falta. No se reservan buffers de audio
al mover los controles.

La conversión de decibelios a ganancia lineal se puede expresar así:

```cpp
ganancia = std::pow(10.0f, decibelios / 20.0f);
```

Por ejemplo, +6 dB corresponde aproximadamente al doble de amplitud, y -6 dB
a la mitad. JUCE realiza esa conversión con `juce::Decibels::decibelsToGain`.

## Verificación

Compilación Debug x64 correcta y 44 comprobaciones de audio aprobadas, incluyendo
las 23 de la versión anterior y 21 nuevas:

- Respuesta neutra, refuerzo y reducción a 44.1, 48 y 96 kHz.
- Efecto de cada banda en frecuencias cercanas y lejanas.
- Cambios rápidos y separación de canales estéreo.
- Restablecimiento de las bandas a una respuesta neutra.
- Independencia de A/B e integración del EQ antes del crossfader.
- Detección de exceso de nivel y corrección al bajar volumen.

Se comprobó la interfaz cambiando graves de A a +6 dB, observando que los controles
de B seguían a cero y pulsando **Restablecer EQ** para devolver A a cero.
La escucha con canciones propias debe comprobarse siguiendo los pasos anteriores.

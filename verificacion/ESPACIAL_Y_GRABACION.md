# Experiencia espacial y grabación

La opción «Espacial / experiencia 8D» aparece en el selector del panel derecho,
tanto en modo personal como en modo DJ. Usa auriculares estéreo. El efecto viene
desactivado y sus ajustes se guardan entre sesiones en `spatial.json`.
En ventanas pequeñas puedes desplazar el panel para llegar a todos los controles.

## Controles

- En modo personal se procesa toda la salida del reproductor, incluidos los fundidos.
- En modo DJ elige Plato A o Plato B. Cada plato conserva sus propios ajustes.
- Activa la experiencia 8D y ajusta Intensidad (0–100 %).
- Segundos por vuelta controla la velocidad: 4–60 segundos por recorrido completo.
- Invertir giro cambia el sentido suavemente.
- Desactiva Giro automático para mantener una posición fija. Orientación cambia
  esa posición o desplaza el recorrido del giro. 0° es delante, +90° derecha,
  −90° izquierda y ±180° detrás.
- Apertura estéreo separa los dos emisores virtuales entre 20° y 120°.
- Restablecer vuelve a los valores iniciales y desactiva el efecto.

Empieza con intensidad 70–80 %, una vuelta de 12–20 segundos y apertura 60°.
Un volumen moderado permite comparar mejor los cambios.

## Qué hace el motor

`SpatialProcessor` convoluciona cada canal con respuestas binaurales medidas
(HRTF KEMAR, campo difuso, elevación cero). Conserva dos emisores para no sumar
a mono una canción estéreo ni cancelar señales en contrafase. Interpola entre
direcciones cada 5° y actualiza los filtros cada 16 muestras; los controles de
mezcla y movimiento usan rampas. El historial permanece actualizado durante el
bypass y no se reservan buffers ni se leen archivos en el callback de audio.

Los filtros se remuestrean con sinc y ventana al preparar el dispositivo. Las
mediciones originales están incluidas en el ejecutable: no se necesita Internet.
`Resources/generate_hrir.py` genera la tabla desde `Resources/diffuse.zip`.

Créditos: Bill Gardner y Keith Martin, MIT Media Laboratory (1994).
Fuente y condiciones: https://sound.media.mit.edu/resources/KEMAR.html
Consulta también `Resources/KEMAR-LICENSE.txt`.

El efecto es una espacialización binaural horizontal genérica. No ofrece una
HRTF personalizada, seguimiento de cabeza ni movimiento vertical. La sensación
de delante/detrás y de distancia varía entre personas, auriculares y canciones;
no es posible garantizar una experiencia «perfecta» para todos. Evita activar
otro espacializador del sistema al evaluar este efecto.

## Grabar y exportar

1. Prepara tu canción, cola o mezcla A/B, ecualizador y efecto espacial.
2. Pulsa **Grabar salida**. Se crea automáticamente un WAV estéreo de 24 bits,
   a la frecuencia del dispositivo. El contador indica el audio aceptado.
3. Reproduce y mezcla. La toma incluye exactamente la salida del programa:
   efectos, transiciones, cambios de modo, pausas, silencios y volumen general.
   El programa no usa el micrófono ni captura sonidos de otras aplicaciones.
4. Pulsa **Finalizar**. Se vacía la cola de escritura y se verifica el archivo.
5. Pulsa **Exportar WAV/FLAC** y escribe un nombre nuevo terminado en `.wav` o
   `.flac`. FLAC comprime sin pérdida; WAV ocupa más espacio. La exportación se
   hace en segundo plano y conserva la toma original. No exporta MP3 todavía.

**Ver tomas** abre `Música/DJ Music/Grabaciones`. La ruta completa también aparece
en la ayuda del botón y del estado. Cada toma usa un nombre nuevo. Aunque no
exportes, el WAV original queda guardado. Puedes importar luego una toma con
«Agregar música» para volver a escucharla.

La grabadora usa una cola en RAM de ocho segundos y un hilo dedicado al disco.
Al cerrar la aplicación se finaliza la toma. Una protección de picos enlazada
para ambos canales, con recuperación de 80 ms, limita la salida a 0.98 para
evitar desbordamiento digital. No sustituye un limitador de mastering ni garantiza
la ausencia de picos entre muestras: si aparece «Nivel alto», baja el volumen o
el EQ para mantener la dinámica.

Si el disco no sigue el ritmo, falta espacio o cambia el dispositivo de audio,
el programa interrumpe la toma y muestra un aviso. No mezcla frecuencias de
muestreo en el mismo archivo. Si la parte grabada se valida, se permite exportar
esa parte con el aviso correspondiente. El WAV clásico se limita antes de 4 GiB;
para sesiones más largas hay que iniciar otra toma. No sobrescribe exportaciones
existentes: utiliza otro nombre.

Con `DJMUSIC_DATA_DIR`, las tomas van a `Recordings` dentro del directorio de
prueba; la biblioteca habitual y sus canciones no se modifican.

## Archivos para aprender

- `SpatialProcessor.*`: objetivos atómicos, rampas, remuestreo, convolución FIR.
- `SpatialPanel.*`: controles JUCE y enlace a un procesador.
- `DJMixer.cpp`: EQ → espacial de cada plato → crossfader y volumen.
- `PersonalPlayer.h`: espacial después de la mezcla del reproductor personal.
- `AudioRecorder.*`: cola SPSC, hilo de escritura WAV, protección y exportación.
- `RecordingSession.cpp`: botones, rutas, guardado de ajustes y trabajo de exportación.
- `Tests/SpatialRecordingTests.cpp`: comprobaciones de audio y archivos.

El código anterior a esta etapa está en `respaldo-biblioteca-v6`.

## Compilar y probar

Desde la carpeta principal del proyecto, en PowerShell:

```powershell
& '.\verificacion\Compilar.ps1' -Pruebas
& '.\verificacion\build\DJMusic_artefacts\Debug\DJ Music.exe'
```

Las pruebas no reproducen sonido por los altavoces. Comprueban bypass exacto,
dirección y retardo entre oídos, contrafase estéreo, frecuencias de muestreo,
bloques de distinto tamaño, controles inválidos, movimiento y guardado de ajustes;
también picos, muestras no finitas, formato de grabación, vaciado al finalizar,
contenido procesado, exportaciones WAV/FLAC y protección de archivos existentes.
La calidad percibida requiere además escucha con tus propios auriculares.

Verificación del 3 de diciembre de 2026: compilación Debug x64 y 159 comprobaciones
aprobadas. También se activó el espacial y se grabó una señal de prueba desde la
interfaz en una biblioteca aislada. La toma WAV y su exportación FLAC contienen
501120 frames cada una (10.44 segundos, 48 kHz, estéreo, 24 bits), con audio no
nulo. Esto verifica el funcionamiento; no constituye una evaluación de escucha.

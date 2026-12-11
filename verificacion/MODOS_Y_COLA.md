# Etapa 5: modo personal, modo DJ y cola editable

## Elegir el modo

El selector superior derecho cambia entre **Modo personal** y **Modo DJ**.
Ambos utilizan la misma biblioteca, pero tienen reproducción y ecualizadores
independientes. Cambiar de modo pausa el anterior: no mezcla el sonido de las dos
pantallas. Al volver, puedes reanudar manualmente.

En modo DJ siguen disponibles los platos A/B, su ecualización y el crossfader.
El modo personal presenta un reproductor, ecualizador general, cola y fundido
automático entre canciones.

## Biblioteca y cola son diferentes

La biblioteca conserva las listas y sus archivos. La cola contiene el orden
temporal de reproducción. Quitar una entrada de la cola no elimina el archivo ni
lo quita de la lista.

- **Escuchar lista:** reemplaza la cola con la lista seleccionada y empieza a
  reproducirla con el orden elegido. Esta acción sustituye la cola anterior.
- **Reproducir después:** agrega la canción seleccionada al principio de la cola.
- **Al final de la cola:** la agrega al final.
- **Subir / Bajar:** mueve la entrada seleccionada en la cola.
- También puedes **arrastrar** una entrada a otra posición.
- **Quitar:** elimina solo la entrada seleccionada de la cola.
- Un doble clic en la biblioteca reproduce esa canción en el modo personal.

Puedes agregar una canción más de una vez de forma manual. Cada entrada tiene su
propia identidad y posición. El orden automático evita duplicar los archivos que
agrega, pero respeta las repeticiones que hayas pedido a mano.

El selector de orden permite **En orden**, **Aleatorio** e **Inteligente**. Cambia
el orden de las entradas automáticas conservando las posiciones manuales. Al
reordenar con arrastre o Subir/Bajar, el orden de la cola queda protegido: no se
baraja de nuevo por cambiar el selector. **Escuchar lista** crea una cola nueva.

Los archivos nuevos importados en modo personal se agregan a la cola en el orden
automático elegido, conservando lo que ya habías organizado.

## Fundido entre canciones

**Entrada antes del final** permite elegir de 0 a 12 segundos. Por ejemplo, 4 s
inicia la siguiente canción unos cuatro segundos antes de terminar la actual y
cambia progresivamente sus volúmenes. Cero desactiva la superposición.

Para archivos cortos se limita el fundido a la mitad de la duración de cualquiera
de las dos canciones. Así la siguiente no se consume entera en la transición y
la actual no se corta al principio. El control es un fundido por tiempo; no
sincroniza los golpes ni cambia el BPM.

La canción preparada se reserva al aproximarse el final. Aparece como
**Preparada** o **Entrando** junto al tiempo de reproducción. **Reproducir después**
puede sustituir una precarga que todavía no empezó; la anterior vuelve a la cola.
Una vez que el fundido está entrando, los cambios afectan las canciones que siguen.
Detener devuelve la canción reservada a la cola.

- Pausar detiene ambas canciones si hay un fundido en curso.
- Reproducir continúa desde la pausa.
- Detener vuelve al inicio y no avanza por sí solo.
- Siguiente, durante un fundido, pasa directamente a la canción que estaba entrando.
- Al terminar una cola vacía se detiene, salvo que esté marcado **Repetir lista**.

## Guardado y recomendaciones

Se guardan la cola pendiente, sus elecciones manuales, la canción actual, el orden,
el tiempo de fundido, el ecualizador personal y Repetir lista en `personal.json`.
La cola es global para la escucha personal, independiente de la lista que estés
explorando en la biblioteca.

Al abrir se recupera la canción actual en pausa desde el inicio. No comienza a
sonar automáticamente y no se guarda todavía la posición exacta de escucha.
Durante un fundido, la canción entrante también se conserva al guardar para que
no desaparezca al cerrar.

El selector lateral alterna **En cola** y **Sugerencias locales**. Las sugerencias
usan el análisis aproximado ya explicado en `SELECCION_MUSICAL.md`; en modo
personal sus botones agregan después o al final. No son recomendaciones de un
catálogo externo.

## Qué queda para las siguientes etapas

Esta entrega separa las pantallas, implementa la cola y el fundido por segundos.
Todavía faltan el audio espacial/8D, los efectos de mezcla, la grabación y
exportación, y el descubrimiento de títulos que no están importados. No se
muestran controles que pretendan realizar esas funciones aún.

## Para estudiar el código

| Archivos nuevos | Responsabilidad |
| --- | --- |
| `ListeningQueue.h` y `.cpp` | Entradas independientes, orden manual y automático, JSON |
| `PersonalPlayer.h` y `.cpp` | Dos fuentes internas para reproducir y superponer canciones |
| `PersonalControls.h` y `.cpp` | Transporte, tiempos, EQ personal y fundido |
| `EditableQueuePanel.h` y `.cpp` | Cola visible, arrastre y botones |
| `PersonalSession.cpp` | Cambio de pantalla y guardado de la escucha personal |
| `Tests/PersonalTests.cpp` | Pruebas de cola y reproducción con audio generado |

También se actualizaron `MainComponent.*`, `Session.cpp`, `Deck.h`,
`RecommendationPanel.h`, `CMakeLists.txt` y el punto de entrada de las pruebas.
Los nuevos archivos de código están dentro de `Source`, salvo los de `Tests`.

El respaldo anterior completo está en `respaldo-seleccion-v4` e incluye `Source`,
`Tests` y `CMakeLists.txt`. Las listas de la biblioteca mantienen el mismo formato.

Para compilar y ejecutar las comprobaciones, cierra la aplicación y ejecuta desde
la carpeta principal:

```powershell
& '.\verificacion\Compilar.ps1' -Pruebas
& '.\verificacion\build\DJMusic_artefacts\Debug\DJ Music.exe'
```

Las pruebas procesan audio sin emitirlo por los altavoces. Verifican superposición,
pausa, continuación, parada, cola vacía, repetición, límites para canciones cortas,
archivos ausentes, orden manual y recuperación JSON. La revisión de interfaz usa
una biblioteca temporal para no modificar tus listas habituales.

Resultado del 3 de diciembre de 2026: compilación Debug x64 correcta y 95
comprobaciones aprobadas. En la ventana se verificaron reordenamiento con botones,
arrastre, selección de modos y ecualizadores separados. Al reabrir la biblioteca
temporal se recuperaron la canción en pausa, la entrada pendiente, un fundido de
dos segundos y graves personales a +3 dB.

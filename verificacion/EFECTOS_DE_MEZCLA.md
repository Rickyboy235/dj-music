# Punto 1: filtro, eco y reverberación

En el selector del panel derecho, abre **Efectos: filtro, eco y sala**.
En modo DJ selecciona **Efectos del plato A** o **Efectos del plato B**. En modo
personal los efectos se aplican a la mezcla del reproductor, incluidos sus fundidos.
Cada destino guarda sus propios ajustes en `effects.json`.

Todos los efectos comienzan desactivados. Desplaza el panel para ver los controles
que queden fuera de una ventana pequeña.

## Filtro

- **Pasa bajos** deja pasar las frecuencias graves y reduce los agudos: sirve
  para oscurecer una canción mientras entra otra.
- **Pasa altos** reduce los graves: puede ayudar a dejar espacio al bajo de la
  canción entrante.
- **Frecuencia del filtro** recorre de 20 Hz a 20 kHz; el motor limita el corte
  según la frecuencia del dispositivo de audio.
- Para volver al sonido original selecciona **Filtro desactivado**.

No sustituye al ecualizador de tres bandas: es un efecto adicional de transición.

## Eco

- **Activar eco** añade repeticiones.
- **Tiempo entre repeticiones**: 50–1500 ms.
- **Realimentación**: 0–80 %. Cuanto mayor sea, más repeticiones escucharás.
- **Mezcla de eco**: 0 % conserva el audio directo; 100 % deja solo las repeticiones.

Empieza con 350 ms, realimentación 35 % y mezcla 20–25 %. El tiempo está en
milisegundos: la sincronización con BPM corresponde al siguiente punto del proyecto.
Los cambios de tiempo funden dos lecturas durante 50 ms para evitar un salto
directo entre posiciones del retardo. La realimentación filtra agudos y tiene un
límite de nivel interno para evitar crecimiento sin control.

## Reverberación

- **Activar reverberación** añade una cola de ambiente.
- **Tamaño de la sala** cambia la duración y amplitud del ambiente simulado.
- **Absorción de agudos** oscurece progresivamente la cola.
- **Mezcla de reverberación** combina el audio directo y el ambiente.

Empieza con sala 45 %, absorción 50 % y mezcla 15–20 %. El motor usa dos
reverberadores independientes para conservar contenido estéreo en contrafase.
La sensación de movimiento binaural sigue estando en el apartado de experiencia 8D.

## Combinaciones y grabación

El orden del modo DJ es **EQ → filtro → eco → reverberación → espacial 8D →
volumen de plato y crossfader → volumen general → protección de picos → grabadora**.
En modo personal los efectos se aplican después de combinar sus reproductores
internos y antes del volumen general; el espacial se aplica después del mezclador.
Por eso el volumen general a cero silencia también las colas del modo personal.

Puedes grabar una transición y exportarla como antes: **Grabar salida → Finalizar →
Exportar WAV/FLAC**. Incluye todos los efectos que escuchas. Si el nivel sube demasiado,
reduce las mezclas de efectos, el EQ o el volumen para conservar la dinámica.

Activar, desactivar y cambiar las mezclas usa rampas de 60 ms. **Restablecer efectos**
desactiva los tres, restaura los valores iniciales y vacía sus colas después del
fundido a bypass. Los efectos apagados conservan exactamente el audio de entrada.
Los buffers se reservan al preparar el dispositivo, sin lecturas de disco ni
reservas de memoria durante el procesamiento de los efectos.

## Archivos para aprender

- `Source/EffectsProcessor.*`: filtros, buffer circular de eco, reverberación y rampas.
- `Source/EffectsPanel.*`: controles visuales y enlace al destino seleccionado.
- `Source/EffectsSession.cpp`: guardado de ajustes y selección de A, B o personal.
- `Source/DJMixer.cpp`: ubicación de los efectos dentro de la mezcla y volumen final.
- `Tests/EffectsTests.cpp`: respuesta de filtros, tiempos y colas, estéreo,
  cambios de parámetros, independencia A/B y grabación de audio procesado.

El respaldo anterior a este punto está en `respaldo-listas-v8`.
Los puntos 2–5 se implementarán después de probar cada etapa con el usuario.

Verificación: compilación Debug x64 y 193 comprobaciones automáticas aprobadas.
También se abrió el panel en una biblioteca temporal, se comprobó su desplazamiento
y se activaron eco y reverberación personales y reverberación de B. El archivo de
ajustes conservó esos destinos independientes y dejó A sin reverberación.
La prueba de escucha de canciones propias corresponde al usuario antes del punto 2.

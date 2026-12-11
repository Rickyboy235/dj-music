# Transiciones y sincronización DJ

El punto 2 añade al Modo DJ un panel llamado **Transiciones y Sync DJ**.
Se muestra en la barra lateral cuando está activo el Modo DJ.

## Qué hace

- Analiza A y B para estimar BPM y el primer golpe.
- Permite corregir manualmente BPM y desplazamiento del primer golpe.
- Sincroniza la canción entrante con el siguiente golpe del plato que está sonando.
- Ajusta la velocidad de reproducción dentro de un límite seguro de ±20 %.
- Permite un fundido lineal o de potencia constante (equal power).
- El fundido puede expresarse en segundos o en 4, 8, 16 o 32 golpes.
- Permite cancelar una transición sin saltar al extremo contrario.
- Guarda los ajustes del panel en `transitions.json`.

## Cómo probarlo

1. Compila y abre la aplicación:

   ```powershell
   & '.\verificacion\Compilar.ps1' -Pruebas
   & '.\verificacion\build\DJMusic_artefacts\Debug\DJ Music.exe'
   ```

2. En Modo DJ carga una canción en A y otra en B.
3. Pulsa **Analizar A** y **Analizar B**.
4. Reproduce A y deja B pausado.
5. Usa **Sync B con A** para que B entre en el siguiente golpe, o activa
   **Alinear entrada** y usa un fundido configurable.
6. Cambia entre **Segundos**, **4 golpes**, **8 golpes**, **16 golpes** y
   **32 golpes**. **Equal power** mantiene una sensación de volumen más estable
   durante el cruce.
7. Pulsa **Cancelar transición** para detener una transición en curso.

## Límites actuales

El BPM automático es una estimación y puede corregirse desde el panel. La
sincronización usa una rejilla constante: todavía no detecta cambios de tempo,
compases ni tonalidad. El ajuste de velocidad también cambia el tono; el modo
de conservación de tono queda como una mejora posterior.


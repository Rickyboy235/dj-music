# DJ Music

Aplicación de escritorio para reproducir y mezclar música local. Incluye dos
platos DJ, listas, cola personal, ecualizador, efectos, experiencia espacial,
grabación y sincronización de BPM.

## Requisitos

- Windows 10/11
- Visual Studio 2022 o posterior con la carga de trabajo **Desarrollo para el
  escritorio con C++**
- CMake 3.22 o posterior
- Conexión a Internet en la primera configuración: CMake descarga JUCE 8.0.17

## Compilar y probar

Abre PowerShell en la carpeta del repositorio y ejecuta:

```powershell
& '.\verificacion\Compilar.ps1' -Pruebas
```

Para abrir la aplicación después de compilar:

```powershell
& '.\verificacion\build\DJMusic_artefacts\Debug\DJ Music.exe'
```

La carpeta de compilación y la copia local de JUCE no se suben a GitHub. El
script prepara ambas al compilar.

## Para empezar

1. Importa canciones desde el apartado de biblioteca. La aplicación guarda una
   copia administrada para que la reproducción no dependa del USB original.
2. Crea listas y agrega canciones desde la biblioteca.
3. Usa **Modo personal** para escuchar música con cola, EQ y efectos.
4. Usa **Modo DJ** para cargar A y B, mezclar y configurar transiciones.
5. Consulta las guías de la carpeta `verificacion` para conocer cada función.

## Documentación

- `verificacion/LEEME.md`: estructura del proyecto y pasos de compilación.
- `verificacion/MODO_DJ.md`: platos A/B y mezclador.
- `verificacion/MODOS_Y_COLA.md`: reproducción personal y cola.
- `verificacion/EFECTOS_DE_MEZCLA.md`: EQ, filtro, eco y reverberación.
- `verificacion/ESPACIAL_Y_GRABACION.md`: efecto espacial y exportación.
- `verificacion/TRANSICIONES_Y_SYNC.md`: fundidos y sincronización de BPM.

## Gemini

Este repositorio contiene el código fuente para que un asistente de desarrollo
como Gemini pueda revisarlo y proponer cambios. No necesita una clave de Gemini
para compilar la aplicación. Si se agrega una integración de Gemini al programa,
la clave debe configurarse localmente y nunca guardarse en el repositorio.

## Licencias

El código propio de DJ Music está bajo la licencia MIT (consulta `LICENSE`).
JUCE se descarga por separado durante la configuración y conserva sus propios
términos. El archivo `verificacion/Resources/KEMAR-LICENSE.txt` contiene la
licencia del conjunto de datos usado para la experiencia espacial.

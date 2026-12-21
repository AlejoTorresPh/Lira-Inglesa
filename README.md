# LIRA INGLESA

Instrumento virtual **VST3** (Windows y macOS) que reproduce una lira inglesa / glockenspiel y un xilófono, pensado para tocarse en **FL Studio** con un teclado MIDI, con el Piano roll o haciendo clic directamente sobre las barras. Cumple la misma función que la app *Lira · Toca Xilófono con Notas*: barras con el nombre de cada nota (letra y Do‑Re‑Mi) que suenan al tocarlas.

![Interfaz](docs/gui_lira.png)

## Características

- **25 barras** cromáticas en dos grupos separados por un hueco, con dos filas como un glockenspiel real: a la izquierda **10 barras desde A#** y a la derecha **15 barras desde A**. Cada barra muestra su nota (C, D, E… y Do, Re, Mi…).
- **Toca con el ratón**: clic para golpear, arrastra para hacer un glissando. Golpear más arriba en la barra suena más fuerte.
- **Dos timbres**: *Lira* (metálico y brillante, con armónicos de campana) y *Xilófono* (madera). Todo el sonido se sintetiza, no usa muestras.
- **Controles**: Dinámica (sensibilidad a la velocidad), Sustain (cuánto suena la barra), Release (apagado al soltar la tecla) y Volumen. Doble clic en una perilla la deja en su valor por defecto.
- Pedal de sustain (CC 64), *All Notes Off*, 32 voces, estado guardado con el proyecto y automatizable desde FL Studio.
- Interfaz nítida en pantallas de alta densidad (HiDPI).

### Rango MIDI

Con la convención de FL Studio (donde la nota 60 se llama C5):

- Grupo izquierdo: **A#5 (70) – G6 (79)**, 10 notas.
- Grupo derecho: **A6 (81) – B7 (95)**, 15 notas.

La nota G#6 (80) y las que están fuera de esos grupos se ignoran.

## Compilar en GitHub (Windows y macOS)

El repositorio incluye un flujo de trabajo de GitHub Actions (`.github/workflows/build.yml`) que compila el plugin en máquinas Windows y macOS de GitHub, sin instalar nada en tu equipo.

```bash
git remote add origin https://github.com/<tu-usuario>/lira-inglesa.git
git push -u origin main
```

1. En GitHub abre la pestaña **Actions**; la compilación empieza sola al hacer push (tarda unos 10–15 minutos la primera vez).
2. Al terminar, descarga los `.zip` desde **Artifacts**.
3. Para publicar una versión descargable, crea una etiqueta y súbela:
   ```bash
   git tag v1.0.0 && git push origin v1.0.0
   ```
   Los `.zip` aparecerán en **Releases**.

## Instalación

| Sistema | Copia la carpeta `LIRA INGLESA.vst3` en |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3\` |
| macOS | `/Library/Audio/Plug-Ins/VST3/` (o `~/Library/Audio/Plug-Ins/VST3/`) |

**macOS**: al descargar desde un navegador el sistema marca el archivo como "en cuarentena". Si FL Studio no lo carga, ejecuta en Terminal:
`xattr -cr "/Library/Audio/Plug-Ins/VST3/LIRA INGLESA.vst3"`
(el plugin va firmado de forma *ad hoc*, no con un certificado de Apple Developer).

### En FL Studio

1. **Options → Manage plugins → Find installed plugins** (o *Start scan*).
2. Busca **LIRA INGLESA** en la lista de plugins instalados (VST3) y añádelo a un canal.
3. Toca con tu teclado MIDI, dibuja notas en el Piano roll dentro de esos rangos, o haz clic en las barras.

## Compilar en tu equipo (opcional)

Necesitas CMake 3.22+ y un compilador de C++17 (Visual Studio 2022 en Windows, Xcode en macOS).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

CMake descarga JUCE 8.0.8 por sí mismo. El resultado queda en `build/LiraInglesa_artefacts/Release/VST3/`.

Opciones: `-DLIRA_STANDALONE=ON` (app independiente para pruebas), `-DLIRA_BUILD_TESTS=ON` (test que genera audio y captura la interfaz), `-DLIRA_JUCE_DIR=<ruta>` (usar una copia local de JUCE).

## Estructura

```
Source/LiraEngine.h        síntesis modal (barras de metal / madera)
Source/PluginProcessor.*   audio, MIDI y parámetros
Source/PluginEditor.*      interfaz gráfica
Tests/RenderTest.cpp       prueba de audio y captura de la interfaz
```

## Licencia

Este proyecto usa [JUCE](https://juce.com), disponible bajo AGPLv3 o bajo licencia comercial. Si distribuyes el plugin compilado, debes cumplir una de las dos: publicar el código fuente bajo AGPLv3 o adquirir una licencia de JUCE. Para uso personal no hay obligación. Elige y añade el archivo `LICENSE` que corresponda antes de hacer público el repositorio.

El diseño de la interfaz es original; no incluye imágenes, logotipos ni marcas de terceros.

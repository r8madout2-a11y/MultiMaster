# MultiMaster V1.0 — DJ MXIKE

## Compilar
**En la nube (sin instalar nada):** crea un repositorio en GitHub, sube TODO el contenido de esta carpeta
(incluida `.github`), abre la pestaña *Actions* y descarga los artefactos VST3 e Instalador.

**En tu PC:** instala Visual Studio 2022 (C++ escritorio), CMake y Git, y ejecuta:

    cmake -B build -A x64
    cmake --build build --config Release

Copia `MultiMaster.vst3` a `C:\Program Files\Common Files\VST3` y reescanea en FL Studio o Ableton.

## Cadena de señal
Input > EQ 8 bandas > multibanda (120 / 1k / 6k Hz) > exciter > M/S > limitador 4x > Gain Match / Output

## Uso
1. Elige un preset por género y categoría (es un punto de partida).
2. Ajusta los Threshold viendo las barras de reducción.
3. Baja Lim Thresh para ganar volumen; vigila Limiter GR (más de 3–4 dB suele notarse).
4. Activa Gain Match y compara con Bypass global.
5. Doble clic en una perilla la restaura.

Guardar/Cargar exporta e importa archivos `.mxpreset`. Para actualizar: cambia el código, sube la versión
en CMakeLists.txt e installer.iss y vuelve a compilar.

Juce tiene licencia propia (AGPLv3 o comercial): revísala antes de vender o distribuir el plugin.

## Pruebas pendientes
Compilación, pluginval, FL Studio, Ableton, 44.1–192 kHz, automatización y cambios de preset.

## Limitaciones de esta etapa
- Faltan: Smart Mastering, Transient Shaper, Dynamic EQ, Density, Clarity, favoritos, búsqueda,
  biblioteca de usuario, A/B, deshacer, medidor RMS y control Mix.
- Lookahead fijo en 5 ms y oversampling fijo en 4x. Cruces fijos.
- Gain Match solo atenúa. No compensa ganancia automáticamente de otra forma.
- La protección final recorta sobreimpulsos mínimos; el true peak entre muestras puede superar
  ligeramente el Ceiling (usa -1 dB para streaming). El exciter no usa oversampling.
- LUFS aproximado: contrástalo con un medidor de referencia.

# Astral Audio - 6 plugins VST3 + instalador (Windows)

| Plugin | Que hace | Color |
|---|---|---|
| **BACKVERB** | Carga/graba/arrastra una voz y genera la **reverb invertida de la primera silaba** (efecto abajo, audio arriba) | Azul |
| **STUTTERVOX** | Mismo flujo: genera el **tartamudeo** ("t-t-t-te") de la primera silaba | Morado |
| **CHOIRDROP** | Convierte una voz en **canticos de estadio / multitud** (sin armonias ni cambios de tono) | Verde |
| **VO-MIX** | Asistente de mezcla vocal estilo VocalDose: estilos por artista, chat, cadena completa, espectro en vivo | Rosa |
| **TOLO** | Instrumento: tololoche (contrabajo) por modelado fisico | Ambar |
| **ECLIPSE** | Casete / cinta / vinilo lo-fi con TAPE STOP y 10 presets | Naranja |

## Como usar BACKVERB y STUTTERVOX
1. Pon el plugin como **insert en el canal de la voz**. Sin audio cargado NO hace nada (deja pasar la voz tal cual).
2. Carga el audio: **arrastralo** a la ventana, pulsa **IMPORTAR**, o pulsa **REC** y reproduce la voz en el DAW (al parar, el plugin guarda en que segundo del proyecto estaba).
3. Arriba ves el audio con la **primera silaba** marcada; abajo, el **efecto generado**. Cambia las perillas y el efecto se regenera.
4. Escuchalo con **ESCUCHAR EFECTO** / **ESCUCHAR TODO**.
5. Para usarlo en tu proyecto, tienes dos caminos:
   - Dale play en el DAW: el efecto suena **sincronizado justo antes de la primera silaba** (ajusta **CLIP START** si importaste el audio y no empieza en el segundo 0).
   - O **arrastra la onda del efecto** a una pista del DAW (o **EXPORTAR WAV**) y colocala tu.

## Como obtener el instalador (sin instalar nada en tu PC)
1. Descomprime este zip encima de tu carpeta anterior (Reemplazar archivos).
2. En esa carpeta abre la terminal y ejecuta: `git add .`  `git commit -m "nueva version"`  `git push`
3. Pestana **Actions** de tu repositorio: tarda ~20-30 min la primera vez.
4. Cuando termine, baja a **Artifacts**:
   - **Instalador-Astral-Plugins** -> `Instalador_Astral_Audio.exe`
   - **Validacion-plugins** -> `pruebas-automaticas.txt` (pruebas propias) y reportes de pluginval
5. Ejecuta el instalador y vuelve a escanear plugins VST3 en tu DAW.

## Para quien lea el codigo
- `Source/Common/Galaxy.h`: sistema de interfaz compartido (tema, perillas, paneles, medidores, fondo en cache + capa animada).
- `Source/Common/Dsp.h`: filtros, cambio de tono, detector de tono (YIN), retardos, escalas.
- `Source/Common/ClipTool.h`: motor comun de BACKVERB y STUTTERVOX (grabar/importar, analisis de silaba, render, sincronia con el DAW, exportar, guardar en el proyecto).
- `Tests/SelfTest.cpp`: pruebas automaticas que se ejecutan en cada compilacion (nada de ruido NaN, el efecto aparece donde debe, cada plugin cambia el audio, afinacion del tololoche, tape stop...).
- `Source/Preview/Preview.cpp`: genera las imagenes de las interfaces que muestra el instalador.

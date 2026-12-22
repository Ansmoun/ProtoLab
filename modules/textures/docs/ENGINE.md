# MOTOR — Texturas / decals (módulo 5): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 8. El NÚCLEO decide (estado del decal, transform, picking,
> persistencia y compositor software de validación — puro, headless,
> determinista) y la capa raylib APLICA (rasteriza con blending de GPU).

## 1. Qué ES un decal aquí (modelo central)

- **El decal es una ENTIDAD con transform editable en vivo**: textura
  (referencia a un almacén estático de imágenes RGBA), posición sobre la
  superficie (UV 0..1), tamaño (ancho/alto independientes), rotación,
  modo de mezcla (alfa/aditivo/multiplicativo), visibilidad, capa.
- **La superficie es un lienzo con coordenadas UV**: en 2D es el plano de
  la pantalla; en 3D, la cara del objeto. El núcleo NO sabe dibujar: el
  compositor software existe para VALIDAR con números (y para calidad
  baja) — la capa raylib rasteriza lo mismo con blending de GPU.
- **Picking**: `RL_TEX_Pick(uv)` devuelve el decal más alto bajo un punto —
  es lo que hace el sticker amigable (agarrar con el ratón).
- **Persistencia**: `RL_TEX_Save`/`RL_TEX_Load` escriben el estado COMPLETO de
  la bandeja de decals (transformes, capas, modos, textures importadas) a
  disco con magic + versión + CRC — pegar una foto y recuperarla tras
  cerrar es parte del contrato, no un extra.
- **Importar**: la textura llega como bytes RGBA (el consumidor la trae de
  donde quiera: PNG embebido, LoadImage, generación procedural). El
  almacén es estático y acotado.

Restricción declarada: **componer 16 decals sobre lienzo 128×128 ≤ 0.05 ms**
(modo validación/calidad baja), sin malloc, determinista (misma bandeja →
misma composición, memcmp = 0).

## 2. Mundo moderno (de dónde se copia la FORMA, no el código)

- **Decals proyectados (Unreal/Unity deferred decals)**: se adopta la idea
  de que el decal es una entidad del mundo con transform, no un pincel que
  quema píxeles. Se descarta la proyección sobre geometría arbitraria
  (necesita depth buffer de escena: unidad futura; aquí la superficie es
  un lienzo UV).
- **UV editing interactivo**: se adopta como transform en vivo con picking
  (agarrar, escalar, rotar). Se descarta el editor de UVs por vértice.
- **Persistencia de transformaciones**: se adopta tal cual (save/load con
  CRC, formato versionado).

## 3. Mundo de época (de dónde se copia la RESTRICCIÓN)

- **Balazos de Duke 3D / graffiti de la era**: quads con blending sobre la
  superficie, baratos de rasterizar — se adopta el compositor software con
  blending por modo (alfa/aditivo/multiplicativo) como camino de validación
  y calidad baja.
- **Atlas de textures**: se adopta la disciplina del almacén estático
  acotado (n textures registradas, referenciadas por índice) — sin cargas
  dinámicas dentro del núcleo.
- **Sprites con paleta/LUT**: la moderación del coste: en calidad baja el
  compositor salta píxeles (submuestreo), como el arte de la época.

## 4. La fusión y qué se descarta, explícitamente

| Del mundo moderno                        | Del mundo de época                       |
|-------------------------------------------|-------------------------------------------|
| decal = entidad con transform en vivo     | raster con blending por modo (barato)     |
| picking por punto (interacción amable)    | almacén estático tipo atlas               |
| persistencia versionada con CRC           | submuestreo en calidad baja               |
| capas + orden estable (índice)            | rotación con centro (1 seno + 1 coseno)   |

Se descarta de ambos mundos: proyección sobre geometría 3D arbitraria
(depth buffer; hook en ROADMAP para cuando exista Representación 3D (7)),
editor de UVs por vértice, deformación de malla por decal, formatos de
imagen propios (el PNG lo trae el consumidor; aquí solo bytes RGBA).

## 5. Relación con otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rl_tex_compose`).
- **Cámara (3)**: el consumidor aplica la toma; los decals viven en UV de
  superficie, no en píxeles de pantalla.
- **Representación 3D (7) — NO EXISTE AÚN**: los decals 3D proyectados
  quedan anotados en ROADMAP; hoy la superficie es un lienzo (2D nativo y
  cara UV de malla cuando la haya).

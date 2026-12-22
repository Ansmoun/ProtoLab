# textures — REFERENCIAS (puerta 1)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`). Cero código externo.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta textures |
|---|---|---|
| `textures/alfa-AB-textures.md` (A/B contra bgfx B2, BSD-2, lectura-concepto) | decals como entidades vs transient buffers de frame | VEREDICTO CONSERVAR: dominios distintos. ABSORBER 1 (de la propia ficha): actualización parcial por región con lifetime explícito para el compositor — menos upload por frame; el atlas dinámico v0.7 lo materializa (shelves + regiones, rebuild determinista). |
| `godot/bravo-G51-imageloader.md` + `godot/alfa-G2-materiales-shaders.md` | cómo Godot sube y trata imágenes/textures | La textura entra como DATOS (el host alimenta bytes RGBA); el módulo no carga archivos — misma separación host/recurso que Godot entre ResourceLoader y RenderingServer. |
| `defold/bravo-D24-dmimage.md` | formatos de imagen y presupuesto de memoria | Presupuesto de memoria cerrado: almacén estático (8 textures × 128², 64 decals), sin malloc tras Init; rechazo explícito (-1) al agotarse, jamás malloc silencioso. |
| `love/bravo-L11-fs-mount.md` + `love/bravo-L21-datamodule.md` | datos de textura como bytes puros (Data module) | El pixel buffer es del HOST: `RL_TEX_TexturePixels` devuelve puntero crudo, `RL_TEX_Compose` escribe en el lienzo del host — cero copias ocultas. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | Compose es función PURA del estado: mismo estado → mismos bytes (oráculo bit a bit, fuzz con invariantes por iteración, golden del compositor en disco). |
| `phaser/` (arcade 2D, gestión de estados) | edición en vivo de sprites/decals | Set en vivo con validación honesta: textura inexistente rechazada, fuera de rango no-op — el editor nunca corrompe la bandeja. |
| `bgfx/` (B2, transient buffers) | lifetime explícito de recursos de frame | Adopta el CONCEPTO de lifetime: el atlas se reconstruye determinista on-demand; la textura vive mientras el dueño no la borre. Descartado el buffer transitorio por frame (nuestro dominio es persistente). |
| Técnica de época (PSX/N64, docs/ENGINE.md) | rasterización scanline afín sin perspectiva | La técnica de la época ES la firma del módulo: scanline afín (sin corrección de perspectiva), wrap toroidal v0.5 (tile/wrap de PSX/N64) — el oráculo verifica la envoltura bit a bit. |

## Qué se descarta y por qué

- **Perspectiva-correcta (hardware moderno)**: fuera de dominio — la
  corrección por hardware la da la GPU; el núcleo es el compositor de
  validación y la rasterización afín es la técnica de la época buscada.
- **Buffers transitorios por frame** (bgfx): nuestro decal es entidad
  PERSISTENTE con Save/Load; el buffer transitorio no tiene contraparte
  en este dominio (veredicto de la propia ficha A/B).
- **Carga de archivos de imagen** (PNG/JPG): es trabajo de gassets;
  textures consume bytes RGBA ya decodificados.
- **Mipmaps/compresión GPU**: es del módulo textures FUTURO (v2, con
  raylib real); el núcleo C99 se mantiene puro y headless.

## Licencias

Cero código externo: implementación propia C99. bgfx (BSD-2) y Godot
(MIT) se leyeron como concepto; sin copia de fragmentos.

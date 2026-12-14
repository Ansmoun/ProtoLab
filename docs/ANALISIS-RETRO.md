# Análisis: cómo manejaban la luz los juegos retro

Fundamento de diseño de `rlight` (v0.1). Objetivo: iluminación convincente con
coste de la era 8/16-bit, no simulación física.

## 1. Técnicas por generación

### 8-bit (NES, Master System, C64) — sin alpha, sin blending

| Técnica | Ejemplos | Cómo funcionaba |
|---|---|---|
| Cambio de paleta día/noche | Castlevania II, Pokémon R/B/Y | Cada entrada de la paleta se sustituye por su versión oscura. Oscuridad global, cero coste espacial. |
| Gradiente por scanline (copper) | C64, luego Amiga | Oscurecer por línea de barrido: gradiente en 1 dimensión, casi gratis. |
| Tiles negros / máscaras sprite | aventuras tempranas | Pocos círculos de luz duros, sin transición. |

### 16-bit (SNES, Mega Drive) y VGA — llega el blending

| Técnica | Ejemplos | Cómo funcionaba |
|---|---|---|
| **Overlay de oscuridad con huecos radiales** | Zelda: A Link to the Past (mundo oscuro), Ultima VII, Landstalker | Capa oscura sobre la escena con "agujeros" de degradado alrededor de cada luz. El degradado radial se **precalcula una vez** en una textura pequeña y se estampa por luz. La técnica madre. |
| **Blending aditivo por hardware** | SNES (modo adición), chispas, lámparas, explosiones | Brillar = sumar color, no iluminar geometría. |
| Dithering ordenado (Bayer) | Atari ST, Amiga, paletas de 16 | Falso degradado por patrón cuando faltan niveles. |

### PC 90s (256 colores) — la cumbre retro

| Técnica | Ejemplos | Cómo funcionaba |
|---|---|---|
| **Lightmap por tile/celda** | Ultima Underworld, System Shock | Rejilla de niveles de luz **discretos** (típicamente 4-16) propagada desde las fuentes. La cuantización fuerte es la firma visual retro. |
| **Lightmap de baja resolución + multiply** | Diablo (1996) | Lightmap a baja resolución con luces radiales, compuesto multiplicativamente sobre la escena. El abuelo directo de `rlight`. |

## 2. Coste de cada técnica

- Overlay radial: O(luces × área de luz). Barato si el degradado está
  precalculado y se estampa con blending, no por píxel en CPU.
- Lightmap por tile: O(tiles tocados). Cuantizado, muy barato.
- Iluminación por píxel real (Phong, sombras proyectadas): prohibido — es lo
  que esta era NO hacía.

## 3. Decisiones de diseño de `rlight`

1. **Velo de oscuridad con alpha (técnica 1 de LttP) en dos capas:**
   - Capa oscura: lightmap de baja resolución (`scale`, 1/4 por defecto)
     calculado en CPU (rejilla de niveles, O(luces × área)), color global =
     `ambient` ("paleta nocturna", técnica 8-bit), compuesto con blending
     alpha normal. Cada luz recorta la oscuridad radialmente.
   - Brillo de color: sprite de degradado radial 256×256 precalculado una vez
     y estampado con `BLEND_ADDITIVE` por luz (técnica 16-bit SNES).
2. **`RL_SetQuality(n)` cuantiza la luz en n niveles** — homenaje a los
   lightmaps por tile de 4-16 niveles de Ultima Underworld/System Shock.
   Afecta al velo y al brillo. `quality = 0` = suave (estilo Diablo).
3. **Flicker por luz** (seno con semilla propia) — antorchas, casi universal
   en la era.
4. **Sin shaders, sin FBO, sin malloc por frame** (un buffer CPU de
   mapW×mapH bytes reutilizado + un `UpdateTexture`). Presupuesto: 32 luces
   máx (`RL_MAX_LIGHTS`), lightmap 240×135 para 960×540.

**Por qué velo alpha y no multiply (Diablo):** el renderer GL por software
(rlsw) de este sandbox no aplica `BLEND_MULTIPLIED` ni factores de blend
personalizados (verificado empíricamente); el blending alpha y el aditivo sí.
El velo alpha es además la técnica retro original y funciona idéntico en
cualquier renderer. Queda anotado como PENDIENTE v0.2+ un segundo camino
multiply opcional para GPU real.

Lo que queda fuera de v0.2 (PENDIENTE): luces cónicas, sombras proyectadas/LOS
por tiles, dithering Bayer del lightmap.

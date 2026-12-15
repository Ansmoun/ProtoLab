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

## 4. Estelas (v0.3)

Precedente retro: la **persistencia del fósforo** de los CRT (los P1 verdes
de los terminales dejaban estela real) y, ya en la era 16/32-bit, los rastros
de luz de juegos como Lens Flare effects y las estelas de los modos 7.
Implementación: la rejilla de niveles **no se limpia por frame**; decae un
factor por frame (`RL*_SetTrail(p)`, 0 = sin estela). La acumulación es por
MÁXIMO (no suma), así una luz estática conserva su falloff exacto y una luz
en movimiento deja tras de sí el nivel decaído de los frames anteriores.
Estela gratis en 2D (el velo se talla) y en 3D (el charco del suelo).

## 5. Diseño 2D vs 3D (v0.3)

Núcleo común (`rlight_core`): `RLLight`, rejilla `RLGrid` (nivel + color con
estela), cuantización, empaquetado y gradiente radial. Componentes:

- **`rlight2d`** — todo en pantalla: velo de oscuridad (blending alpha) +
  brillo aditivo por sprite (SNES).
- **`rlight3d`** — técnica Diablo 1 (2.5D): la rejilla cubre el rectángulo de
  mundo del suelo; los splats usan distancia 3D (la altura de la luz atenúa
  su charco). El charco se dibuja como mesh aditivo sobre el plano, los
  billboards dan presencia a la fuente y un velo uniforme suave oscurece la
  pantalla (`RL3D_VEIL`).

Lo que queda fuera de v0.3 (PENDIENTE): luces cónicas, sombras proyectadas/LOS
por tiles, dithering Bayer del lightmap, camino multiply opcional para GPU real.

## 6. V2 (v0.4): motor de iluminación, no invocación de luces

Investigación de qué tiene un motor de iluminación moderno y su traducción a
técnicas baratas de la era retro:

| Motor moderno | Qué hace de verdad | Técnica retro equivalente en rlight |
|---|---|---|
| Unreal/Unity: light actors con propiedades | La luz es una ENTIDAD con intensidad, color, animación, dueño | `RLLight`: componente con estado (tipo, style, fade, owner, blocked) |
| Quake: light styles | Animar luces por tabla de niveles, coste cero por píxel | `RLC_StyleLevel`: string `"a..z"` a N fps (presets históricos) |
| Doom: spot/sector lighting | Conos y sectores con luz dirigida | `RL2D/3D_SetSpot(dir, apertura)`: cono recortado en el splat |
| Sombra proyectada (shadow maps) | Oclusión por geometría | Raycast LOS por celda en `RLC_Splat` (rayos ≤96, dilatación 1 celda): sombras reales detrás de columnas, coste de tile-map |
| Emisivos (emissive materials) | Superficies que brillan y NO reciben sombra | Dibujar emisores ENCIMA del velo (2D) o en 2ª pasada 3D tras el velo; su luz con `SetBlocked(false)` |
| Fade in/out, lamp flicker | Animación de intensidad | `RLC_Fade/RLC_LightTick` (lerp de intensidad) + styles de Quake |
| Light propagation / radiosity barato | La luz llena el espacio desde la fuente | `RLC_Splat` sobre la rejilla: el campo ES la luz |

Principio v0.4: la luz no se "invoca", **se enciende desde un objeto** (el
brasero, la lava, la lámpara son los emisores; la luz es su componente), se
propaga como campo bloqueable y se anima con técnicas de tabla de los 90.

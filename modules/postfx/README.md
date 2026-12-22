# ProtoLab — postfx (módulo 18: Post-proceso)

La cadena de post-proceso como **capa parametrizada**, no como código
repartido por el juego (lección sellada: el toon aislado de ShakoTan falló).
El **núcleo DECIDE** (qué efectos corren, con qué intensidad, en qué orden y
bajo qué presupuesto — headless, C99 puro, sin malloc) y la **capa raylib
APLICA** (render-to-texture + un pase GLSL por efecto, con uniforme de
intensidad). El orden es canónico del módulo: paleta → cuantizar → dither →
scanline → viñeta (la época manda: cuantizar ANTES de dither).

Fusión de los dos mundos: [docs/ENGINE.md](docs/ENGINE.md)

```
src/rlp.h          API publica del nucleo (la cadena como dato)
src/rlp_core.c     nucleo: orden canonico, presupuesto con degradacion, presets
src/rlp_raylib.h   capa fina: RT ping-pong + 5 shaders GLSL con uniforme de intensidad
src/rlpf.h + rlpf_core.c  capa FRAME: cuando y con que recursos corre el post (v0.4)
../../examples/postfx/demo.c        escena de muestra conmutando efectos en vivo (U2)
../../test/postfx/test_core.c  31 checks deterministas (orden, presupuesto, toggle en vivo, coste)
../../test/postfx/test_frame.c 26 checks de la capa frame (golden de frames incluido)
../../test/postfx/ghost.c      modo fantasma (-DRLP_DISABLED)
../../test/postfx/test_f0.c    oracle F0 v0.5: 47 checks (ACES, orden-en-datos, RLPX,
                   presupuesto) + golden + fuzz 20k con twin
```

## v0.5.0 (pase F0, 2026-12-18)

- **Orden en datos** (`RLP_Reorder`/`RLP_GetAt`): la cadena es un array
  ordenable por el usuario; el recorrido del backend va por posición.
- **Transiciones enteras** (`RLPX_*`): FADE_OUT/FADE_IN/FLASH con alpha Q8,
  overlay después de toda la cadena.
- **ACES Q16 entera** en rlpf (tonemap sin float, tabla congelada 256 bytes).
- **Bloom real de backend**: bright-pass + blur separable H/V sobre RTs
  quarter-res, composite aditivo bajo la cadena.
- **Fix del contrato de coordenadas**: `RLPP_BeginScene` escala la PROYECCIÓN
  al tamaño del RT, así la escena se dibuja en coordenadas de VENTANA a
  cualquier escala de RT (antes, con RT 0.5x, la escena quedaba recortada al
  cuadrante superior izquierdo). El pop de la pila va DESPUÉS de
  `EndTextureMode` (el flush del batch sube la matriz vigente). Verificado en
  GL 4.5 real (raylib 6 + llvmpipe).

## Uso (solo invocando funciones)

```c
#include "rlp.h"

RLP_Init();
RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);   // intensidad 0..1
RLP_Add(RLP_DITHER,   0.5f, RLP_PRI_HIGH);   // se inserta en su sitio canonico
RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);
RLP_SetBudget(0.06f);                        // suma de pesos declarados

// por frame:
RLP_Tick();                                  // degrada solo si no cabe
// backend: para cada efecto activo (RLP_Get) un pase con su intensidad
```

Escalón global: `RLP_SetQuality(0..3)` — 0 post apagado, 1 cuantizar+dither,
2 +scanline+viñeta, 3 +paleta. Con `-DRLP_DISABLED` el módulo no existe.

## Build

```bash
make test                  # 31 checks (nucleo) + 26 (capa frame) + fantasmas, headless
make demo                  # raylib + GPU (laboratorio); X11ROOT cae a libs del sistema si no existe
make glshot                # demo autonomo: --shot bajo Xvfb/GL 3.3 + oracle de pixeles
```

**Coste medido (sandbox, -O2, 2026-12-18)**: decision 0.0002 ms/Tick
(contrato 0.01), RLPX_Tick 0.0001 ms (contrato 0.001); cadena completa +
bloom quarter-res en GL 4.5 real (raylib 6 + llvmpipe) sin pico de frame;
los pesos por tipo siguen declarados para la GPU real.

**GL 3.3 (2026-12-16)**: fix de la pantalla negra en Intel HD 2000 — el
uniforme MVP del VS debe llamarse `mvp` (nombre que rlgl busca); con
`mvpMatrix` la matriz no se sube y todo pase rasteriza negro. Verificado en
raylib 6 real + GL 3.3 core (llvmpipe/Xvfb): cadena de 3 pases visible,
0% negro. Detalle y bisect: [STATUS.md](STATUS.md).

Estado: [STATUS.md](STATUS.md) · Método: [docs/ENGINE.md](docs/ENGINE.md) · Fases: [docs/ROADMAP.md](docs/ROADMAP.md)

**Dependencias**: ninguna en el núcleo. Los pesos de coste por efecto son
declarados (0.01–0.03) y se verifican en GPU real en Fase 3 (ROADMAP).

## Grid procedural anti-aliased

```c
float w = RLPF_GridLineWidth(distToCamera, pixelScale);
float m = RLPF_GridMask2(x, z, w, gridSize);
```

Ancho de línea por distancia y máscara smoothstep en unidades de mundo,
headless y determinista. ACES y bloom existentes se mantienen intactos.
`make test` incluye 13 checks de grid y `make f0-asan` los repite.

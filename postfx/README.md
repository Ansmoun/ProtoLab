# ProtoLab — postfx (módulo 18: Post-proceso)

La cadena de post-proceso como **capa parametrizada**, no como código
repartido por el juego (lección sellada: el toon aislado de ShakoTan falló).
El **núcleo DECIDE** (qué efectos corren, con qué intensidad, en qué orden y
bajo qué presupuesto — headless, C99 puro, sin malloc) y la **capa raylib
APLICA** (render-to-texture + un pase GLSL por efecto, con uniforme de
intensidad). El orden es canónico del módulo: paleta → cuantizar → dither →
scanline → viñeta (la época manda: cuantizar ANTES de dither).

Fusión de los dos mundos: [docs/MOTOR.md](docs/MOTOR.md)

```
src/rlp.h          API publica del nucleo (la cadena como dato)
src/rlp_core.c     nucleo: orden canonico, presupuesto con degradacion, presets
src/rlp_raylib.h   capa fina: RT ping-pong + 5 shaders GLSL con uniforme de intensidad
demo/demo.c        escena de muestra conmutando efectos en vivo (U2)
tests/test_core.c  18 checks deterministas (orden, presupuesto, presets, coste)
tests/ghost.c      modo fantasma (-DRLP_DISABLED)
```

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
make test                  # 18 checks + modo fantasma (headless, sin GPU)
make demo                  # requiere raylib + GPU (entorno del laboratorio)
```

Estado: [ESTADO.md](ESTADO.md) · Método: [docs/MOTOR.md](docs/MOTOR.md) · Fases: [docs/ROADMAP.md](docs/ROADMAP.md)

**Dependencias**: ninguna en el núcleo. Los pesos de coste por efecto son
declarados (0.01–0.03) y se verifican en GPU real en Fase 3 (ROADMAP).

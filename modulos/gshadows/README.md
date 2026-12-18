# gshadows v0.1.0

Shadow-map direccional CPU para ProtoLab (F3 #11). Produce un depth map
ortográfico Q32 de hasta 1024×1024 a partir de hasta 256 triángulos, con
rasterizado barycentric, recorte honesto y bias estable. No usa GPU ni
stencil volumes.

## Uso

```sh
make test   # oráculo gtest + fuzz 12k
make demo   # dos builds H2 + stats de la escena
make shot   # captura PNG + oráculo de píxeles
make asan   # oráculo + fuzz + demos con ASan/UBSan
```

## Ejemplo

```c
#include "gshadows.h"

int main(void)
{
    GSHTriangle tri;
    int result;
    GSH_Init();
    tri.v[0].x = -1.0f; tri.v[0].y = -1.0f; tri.v[0].z = 2.0f;
    tri.v[1].x =  1.0f; tri.v[1].y = -1.0f; tri.v[1].z = 2.0f;
    tri.v[2].x = -1.0f; tri.v[2].y =  1.0f; tri.v[2].z = 2.0f;
    if (GSH_SetTriangles(&tri, 1) != GSH_OK) return 2;
    if (GSH_Build() != GSH_OK) return 3;
    result = GSH_Test(-0.5f, -0.5f, 4.0f);
    GSH_Shutdown();
    return result == 0 ? 0 : 1;
}
```

Compilación desde la raíz del módulo:

```sh
cc -std=c99 -Wall -Wextra -O2 -Isrc example.c src/gshadows_core.c -lm -o example
./example
```

## Contrato

- Config default: mapa 1024², dirección `(0,0,1)`, bounds `[-1,1]`,
  near=0, far=10 y bias=0.001.
- `GSH_Test` devuelve 1 (luz), 0 (sombra) o -1 (fuera del frustum/antes de Build).
- Techo F1: hasta 3 cascadas con `GSH_SetCascadeCount`, `GSH_BuildAll` y
  consultas `GSH_TestCascade`/`GSH_DepthAtCascade`/`GSH_DumpCascade`.
- Un triángulo con vértices fuera de `[near,far]` se descarta completo y se
  cuenta en `clipped`; los degenerados se cuentan aparte.
- La condición de sombra es `depth > caster && (depth-caster) > bias`.
- Límites: 1024² texels, 256 triángulos y dump con truncado limpio por línea.

## Rendimiento

Medido 2026-12-18 con gcc -O2 y 1000 muestras:

- Build de mapa 1024² con 8 triángulos pequeños: **0.166933 ms ≤ 2.00 ms**.
- Batch de 4096 consultas `GSH_Test`: **0.039700 ms ≤ 0.05 ms**.

Bajo ASan los presupuestos se publican con `GT_ASAN report` (método casa);
la certificación dura se hace en nativo -O2.

## Demo y evidencia

`make shot` ejecuta dos renders idénticos (H2), escribe
`demo/captura_final.png` (160×120) y verifica la paleta con
`tests/pixel_oracle.py`: sombra visible, luz, dos casters y fondo no negro.
La demo construye **2 cascadas** (`builds=2/2`) sin cambiar la captura.
La corrida completa está en `tests/ultima_corrida.log`; el depth map golden
está en `tests/golden/mapa_v1.txt`.

## Límites conocidos y no-objetivos

- No hace PCF, sombras de punto/spot ni oclusion culling; las cascadas son
  contextos estáticos, no selección dinámica por distancia.
- No recorta triángulos contra near/far: los descarta completos.
- No dibuja la escena final; la demo inyecta un canvas software.
- Referencias: `docs/REFERENCIAS.md`; contrato: `docs/DISENO.md`.

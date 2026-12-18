# gscene v0.1.0

Grafo de escena C99 para ProtoLab (F4 #16): hasta 64 nodos con padres
hierárquicos, transforms TRS locales, world matrices composables, attach
générico a huesos y walk preorder determinista. Sin malloc ni ECS oculto.

## Uso

```sh
make test   # oráculo gtest + fuzz 12k
make demo   # jerarquía + attach con H2
make shot   # captura PNG + oráculo de píxeles
make asan   # oráculo + fuzz + demos con ASan/UBSan
```

## Ejemplo

```c
#include "gscene.h"

int main(void)
{
    GSCNodeDef def;
    GSCTransform t = {{0,0,0},{0,0,0,1},{1,1,1}};
    GSCMat4 world;
    GSC_Init();
    t.position.x = 1.0f;
    def.name = "root";
    def.parent = -1;
    def.local = t;
    if (GSC_AddNode(&def) != 0) return 2;
    t.position.x = 1.0f;
    def.name = "child";
    def.parent = 0;
    if (GSC_AddNode(&def) != 1) return 3;
    if (GSC_GetWorld(1, &world) != GSC_OK) return 4;
    GSC_Shutdown();
    return world.m[3] == 2.0f ? 0 : 1;
}
```

Compilación desde la raíz del módulo:

```sh
cc -std=c99 -Wall -Wextra -O2 -Isrc example.c src/gscene_core.c -lm -o example
./example
```

## Contrato

- ids densos `0..63`; padre nulo es **-1**, nunca 0.
- `SetParent`/`Attach` rechazan auto-parent y ciclos.
- Local = `T * R * S` en row-major; world = `world(parent) * local`.
- Walk preorder padre→hijos con hijos en id ASC y visited mask.
- Dirty por subárbol: `SetLocal`/`SetParent` marcan descendientes;
  `GSC_IsDirty`, `GSC_ClearDirty` y `GSC_ClearAllDirty` gestionan flags.
- No hay borrado, serialización ni propagación de eventos en v1.

## Rendimiento

Medido 2026-12-18 con gcc -O2 y 1000 muestras:

- 64 `AddNode`: **0.002120 ms ≤ 0.05 ms**.
- `GetWorld` en cadena de 64 nodos: **0.000895 ms ≤ 0.02 ms**.
- `Walk` de 64 nodos: **0.001868 ms ≤ 0.05 ms**.

Bajo ASan los presupuestos se publican con `GT_ASAN report`; el límite duro
se certifica en nativo -O2.

## Demo y evidencia

`make shot` ejecuta dos renders idénticos (H2), escribe
`demo/captura_final.png` (160×120) y verifica links, huesos, arma y cámara
con `tests/pixel_oracle.py`. El dump golden está en
`tests/golden/nodos_v1.txt`; la corrida completa está en
`tests/ultima_corrida.log`.

## Límites conocidos y no-objetivos

- No borra nodos ni serializa scenes en v1.
- No propaga ready/enter/exit ni mutación diferida.
- Dirty es notificación de subárbol, no caché de world matrices.
- Referencias: `docs/REFERENCIAS.md`; contrato: `docs/DISENO.md`.

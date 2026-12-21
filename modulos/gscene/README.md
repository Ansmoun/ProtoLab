# gscene — grafo de escena 2D/3D

Núcleo C99 determinista para jerarquía de nodos, transforms locales/mundiales,
dos relojes, caché de render invalidable, tracks ATL-like, focus/eventos,
gestos, transiciones, snapshot/restore y predicción de assets.

El host es dueño de `GSCWorld`; el núcleo no usa `malloc`, hilos ni backend gráfico.
Las matrices y raycasts se resuelven mediante la API pública de `gmath`.

## Estado

F0 EN CURSO. La implementación, el oráculo, el golden, el demo headless y
ASan/UBSan están incluidos. Todavía no se declara MADURO: falta la demo visual
con `--shot` + PNG + oráculo de píxeles y la auditoría entre pares.

## Funcionalidad

- IDs con generación, destroy en cascada, nombres únicos y capacidades fijas.
- Transforms 2D/3D con `T·R·S`, matriz inversa y picking 2D/ray.
- Relojes `st`/`at`, tiempos locales monotónicos y cola de redraw.
- Caché por nodo/revisión/asset/dimensiones/tiempo, con invalidación de subárbol.
- Tracks escalares, vec3 (`POS`, `SCALE`), quaternion, easing, repeats, seek,
  pause, replace y `from_current`.
- Focus ordered/nearest, eventos burbujeantes, pointer down/up/activate y
  gestos de ocho direcciones.
- Transiciones DISSOLVE/FADE/MASK con pesos y renders de ambos roots.
- Snapshot little-endian con CRC32, validación de slots/generaciones y
  restauración atómica; callbacks y userdata del mundo actual se conservan.
- Predicción dedupe de assets visibles mediante callback del host.

## Integración con los otros módulos

`gscene` no duplica subsistemas ya reclamados:

| Necesidad | Integración |
|---|---|
| Audio y música | el backend usa la API pública del módulo `audio` |
| Guardado persistente | los bytes de `GSC_Snapshot` pueden guardarse como bloque opaco con `gsave` |
| Carga/streaming | `GSC_Predict` conecta con el host, `gassets` o `gstream` |
| Entrada y tiempo | el host alimenta `GSC_Pointer` y `GSC_Tick`; `ginput`/`gtime` siguen siendo las fuentes |
| Texto/TTF | el host hace layout y crea nodos; `gscene` proporciona transforms, eventos y caché |

## Compilación y verificación

Desde `modulos/gscene`:

```sh
make test       # 232 checks + fuzz determinista de 10.000 casos + golden
make golden     # regenera golden/gscene_snapshot.bin intencionadamente
make demo       # demo headless autocontenida
make asan       # AddressSanitizer + UndefinedBehaviorSanitizer
```

Ejemplo mínimo:

```c
#include "gscene.h"
#include <string.h>

static GSCWorld scene;
GSCNodeDef def;
GSCNodeId node;

GSC_Init(&scene, NULL);
memset(&def, 0, sizeof def);
def.parent = GSC_INVALID_NODE;
def.local = GSC_Transform2D(10.0f, 20.0f, 0.0f, 1.0f);
def.bounds = (GSCRect){0.0f, 0.0f, 320.0f, 180.0f};
node = GSC_AddNode(&scene, &def);
GSC_Tick(&scene, 1.0 / 60.0, 1.0 / 60.0);
(void)GSC_Render(&scene, node, 320.0f, 180.0f, 0.0, 0.0);
```

El demo imprime, entre otros datos, `nodes=2`, los dos relojes, el tiempo local
de render y el tamaño del snapshot. No abre una ventana ni necesita raylib.

## Medición y límites

En la corrida nativa del 2026-12-21, `GT_Budget` midió **0.37–0.40 ms para
200 frames con 32 nodos** (CPU, sin render GPU), muy por debajo del límite de
100 ms de la prueba. Los techos son 256 nodos, 128 tracks, 8 keys/track,
512 entradas de caché, 256 redraws, 8 transiciones, 16 strokes y 128 assets
de predicción. Los detalles de formato y semántica están en `docs/DISENO.md`.

Evidencia de la última corrida: `tests/ultima_corrida.log`.

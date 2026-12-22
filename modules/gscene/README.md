# gscene — grafo de escena 2D/3D

Núcleo C99 determinista para jerarquía de nodos, transforms locales/mundiales,
dos relojes, caché de render invalidable, tracks ATL-like, focus/eventos,
gestos, transiciones, snapshot/restore y predicción de assets.

El host es dueño de `GSCWorld`; el núcleo no usa `malloc`, hilos ni backend gráfico.
Las matrices y raycasts se resuelven mediante la API pública de `gmath`.

## Estado

F0 EN CURSO. La implementación, los oráculos, los goldens, los demos
headless/visual, la captura PNG y ASan/UBSan están incluidos. Todavía no se
declara MADURO: falta la auditoría entre pares y la lectura primaria de las
referencias UI marcadas en `docs/REFERENCIAS.md`.

## Funcionalidad

- IDs con generación, destroy en cascada, nombres únicos y capacidades fijas.
- Transforms 2D/3D con `T·R·S`, matriz inversa y picking 2D/ray.
- Quads UI en el plano 3D: `GSCUiQuadSpawn` crea nodo+cuadrado, malla
  deformable, tilt/rotación por nodo y proyección perspectiva clip/NDC/pantalla.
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
| Texto/TTF | el host hace layout y crea nodos/quads; `gscene` proporciona transforms, perspectiva, eventos y caché |

## Compilación y verificación

Desde `modules/gscene`:

```sh
make test       # 284 checks + fuzz determinista de 10.000 casos + 2 goldens
make golden     # regenera los goldens intencionadamente
make demo       # demo headless autocontenida
make shot       # demo visual + ../../examples/gscene/captura_final.png + pixel oracle 13/13
make asan       # suite + demo visual + ASan/UBSan + pixel oracle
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

Para un menú 3D, el mismo nodo se inclina con un quaternion y la malla se
moldea por vértices:

```c
GSCUiQuad menu;
GSCUiCamera camera;
GSCUiProjectedVertex projected[GSC_UI_QUAD_MAX_VERTICES];
uint32_t count;

def.bounds = (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f};
node = GSCUiQuadSpawn(&scene, &def, 4, &menu);
GSCUiQuadSetVertex(&menu, 2, 2, (GM_Vec3){0.0f, 0.0f, 0.4f});
camera.eye = (GM_Vec3){0.0f, 0.0f, 5.0f};
camera.target = (GM_Vec3){0.0f, 0.0f, 0.0f};
camera.up = (GM_Vec3){0.0f, 1.0f, 0.0f};
camera.fov_y_deg = 45.0f;
camera.aspect = 16.0f / 9.0f;
camera.near_z = 0.1f;
camera.far_z = 100.0f;
GSCUiQuadProject(&scene, &menu, &camera, 640, 360, projected, &count);
```

`make shot` genera la captura real y comprueba píxeles de las dos escenas:

```sh
./build/visual_demo --auto --shot ../../examples/gscene/captura_final.png
python3 ../../test/gscene/pixel_oracle.py ../../examples/gscene/captura_final.png
```

El demo imprime, entre otros datos, `nodes=2`, los dos relojes, el tiempo local
de render y el tamaño del snapshot. No abre una ventana ni necesita raylib.

## Medición y límites

En la corrida nativa del 2026-12-22, `GT_Budget` midió **0.36–0.40 ms para
200 frames con 32 nodos** (CPU, sin render GPU), muy por debajo del límite de
100 ms de la prueba. Los techos son 256 nodos, 128 tracks, 8 keys/track,
512 entradas de caché, 256 redraws, 8 transiciones, 16 strokes y 128 assets
de predicción. Los detalles de formato y semántica están en `docs/DISENO.md`.

Evidencia de la última corrida: `../../test/gscene/ultima_corrida.log`.
Referencias de motores y gaps para un motor maduro: `docs/MOTOR-GRAFICO.md`.

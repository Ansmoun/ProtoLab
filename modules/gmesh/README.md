# gmesh — sistema de mallas (F1 #4, catálogo §6.10)

Mallas con **formatos de vértice declarativos**, **index buffers u16**
y **3 LODs por malla**, con carga **`.glb`** (glTF 2.0 binario) para el
pipeline de ganim. C99 puro, cero malloc tras `GME_Init`, determinista:
el parseo ocurre en la CARGA; en frame solo hay lectura de slices
(punteros vivos a pools estáticos). Diseño completo: `docs/DISENO.md`
(puerta 2, ANTES del código). Referencias: `docs/REFERENCIAS.md`
(puerta 1).

## Ejemplo de uso (compila y corre)

```c
#include "gmesh.h"

GME_Init();
int m = GME_MeshCreate("quad");            /* id 0 */

/* LOD 0: POS|NORMAL|UV, stride 32 */
GME_LODBegin(m, 0, GME_VF_POS | GME_VF_NORMAL | GME_VF_UV, 4, 6);
for (int i = 0; i < 4; i++) {
    GME_VertexData v;
    memset(&v, 0, sizeof v);
    v.pos[0] = (float)(i % 2);  v.pos[1] = (float)(i / 2);
    v.nrm[1] = 1.0f;
    v.uv[0]  = (float)(i % 2);  v.uv[1]  = (float)(i / 2);
    GME_Vertex(m, 0, &v);
}
GME_Tri(m, 0, 0, 1, 2);
GME_Tri(m, 0, 2, 1, 3);
GME_LODEnd(m, 0, 0.5f);                    /* sella: errPx 0.5 */

/* carga GLB (bytes en memoria, p.ej. vía gassets) */
GME_LoadGLB(m, 1, bytes_glb, n_glb);       /* LOD 1, errPx 0 */

/* en frame: punteros vivos, cero parseo */
const GMELodInfo* I = GME_GetLODInfo(m, GME_SelectLOD(m, screenErrorPx));
const void*       verts = GME_VertexPtr(m, I == GME_GetLODInfo(m, 0) ? 0 : 0);
const uint16_t*   idx   = GME_IndexPtr(m, 0);
```

Compílalo: `make demo && ./build/demo_gmesh --auto` (demo headless 8/8
fases que MUESTRA el sistema: construcción, slices, re-basado GLB,
SelectLOD, contratos, stats, H2 ×2 y reset).

## Presupuesto medido (2026-12-18, gcc -O2, GT_Budget límite duro)

| Operación | Medido | Límite |
|---|---|---|
| build 1024 verts + 3060 índices (Begin+V+I+End) | **0.151 ms** | 0.50 |
| `GME_SelectLOD` | **0.000006 ms** | 0.0005 |
| `GME_LoadGLB` 512 verts (JSON+BIN, 1 primitive) | **0.150 ms** | 1.00 |

Método de la casa: `GT_NowMs` en bucle cerrado (200 / 20000 / 100
muestras respectivamente). Log completo: `../../test/gmesh/ultima_corrida.log`.

## Contratos clave

- **IDs = índices de hueco**: `MeshCreate` devuelve el hueco libre más
  bajo; `MeshDestroy` libera el hueco de tabla. Los slices de pools NO
  se compactan hasta `GME_Init` (documentado, O(1)).
- **Builder ÚNICO a la vez**: la reserva es bump-style; abrir otro
  builder con uno abierto = `GME_ERR_LOCKED`. `LODEnd` reclama el
  sobrante exacto (cursor = first + real).
- **Sellado = inmutabilidad**: escribir en un LOD sellado es LOCKED.
- **Carga GLB atómica**: pasada 1 valida TODO antes de abrir builder;
  si la pasada 2 falla, abort reclama el pool y el LOD queda vacío.
  Primitives múltiples se RE-BASAN y concatenan; índices u32/u16 → u16
  con validación (> 65535 = RANGE); el chunk JSON declara longitud CON
  padding (lección OMEGA).
- **Errores como valores**: `GME_OK/GME_ERR_ARG/FULL/LOCKED/RANGE/FMT/
  SIZE` + `GME_GetError()`; jamás exit() ni asserts.

## Verificación

- Oráculo gtest **186 checks, 0 fallos** + fuzz 12k con modelo espejo
  (predice cada resultado incluida la contabilidad de pools) + golden
  byte a byte `../../test/gmesh/golden/mesh_v1.bin` + ASan/UBSan limpio.
- `make test` (oráculo+fuzz), `make asan`, `make demo`.

## Qué NO hace

- No toca la GPU ni dibuja (gbatch/representa3d consumen los punteros).
- No anima (ganim escribe vía su pipeline), no carga de disco
  (gassets), no comprime vértices (techo post-8-puertas).

## Límites

32 mallas · 3 LODs · 65536 vértices · 131072 índices u16 ·
nombre ≤ 31 chars · pool 65536×52 B ≈ 3.4 MB en estáticos.

## Kit procedural code-first (v0.2.0)

```c
int box = GME_KitBox("box", center, half, 0.25f, 0.10f, color, 123);
int octa = GME_KitOcta("octa", center, 2.0f, 0.10f, color, 99);
int merged = GME_KitMerge("merged", sources, 2, 0.0f);
```

Caja biselada con flat shading y color por cara determinista, octaedro
y merge de LOD0 con re-baseo de índices u16. Verificación:
`make test` (210 checks + fuzz) y `make asan`; golden `../../test/gmesh/golden/kit_v1.bin`.

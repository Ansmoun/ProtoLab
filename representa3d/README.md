# representa3d/ — Módulo 7: Representación 3D (datos → geometría)

Que con una imagen + datos se represente en 3D: heightmaps → terreno con
LOD, waypoints → ruta Catmull-Rom. El núcleo genera vértices+normales; la
capa raylib los sube y dibuja.

## Qué hay

```
representa3d/
  Makefile            test | ghost | demo | shot | clean
  src/rlr3.h          API pública (compile-out -DRLR3_DISABLED)
  src/rlr3_core.c     núcleo: terreno (LOD) + rutas (Catmull-Rom)
  demo/demo.c         "el valle": heightmap (PNG o procedural) → 3D + ruta
  tests/test_core.c   oráculo determinista (25 checks con números)
  tests/ghost.c       compile-out
  docs/MOTOR.md       método de los dos mundos (ANTES de programar)
  docs/API.md         referencia de la API
  docs/ROADMAP.md     qué falta (splatting, chunks, GPX)
  ESTADO.md           unidades cerradas con evidencia
```

## Uso mínimo

```c
RLR3_Init(1);
// una imagen grayscale SON datos: bytes 0..255 -> terreno
RLR3_TerrainCfg cfg = { .heightScale = 8.0f, .gridStep = 0.5f, .step = 2 };
int terr = RLR3_TerrainFromBytes(bytes, 64, 64, &cfg);
RLR3_SetLOD(terr, 1);                        // LOD en caliente
int cnt; const float *v = RLR3_MeshVerts(terr, &cnt);
const float *n = RLR3_MeshNormals(terr);
float wp[3*4] = { /* waypoints */ };
int ruta = RLR3_AddRoute(wp, 4, 200);        // Catmull-Rom que PASA por ellos
RLR3_Shutdown();
```

## Verificar

```bash
make test    # 25/25: alturas exactas, normales, LOD, ruta interpolante,
             #        determinismo, presupuestos, límites
make ghost   # compila fuera con -DRLR3_DISABLED
make demo    # "el valle" (--png altura.png importa una imagen real)
```

## Parámetros (nada de todo-o-nada)

- Terreno: `heightScale`, `gridStep`, `step` (LOD 1/2/4 = escalón real de
  calidad; cambia EN CALIENTE con `RLR3_SetLOD`).
- Ruta: nº de waypoints y de muestras del remuestreo.
- Presupuestos medidos: terreno 64×64 = 0.021 ms; ruta 64 wp → 512 pts =
  0.00536 ms (límite 0.05 cada uno).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rlr3_terrain`, gauge `r3_verts`).
- **Cámara (3)**: toma 3D + trauma por API.
- **Deformación (19)**: la malla generada puede pasarse a `RLDF_AddMesh`
  (el consumidor compone; anotado en MOTOR.md §5).

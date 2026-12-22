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
  ../../examples/representa3d/demo.c         "el valle": heightmap (PNG o procedural) → 3D + ruta
  ../../test/representa3d/test_core.c   oráculo determinista (25 checks con números)
  ../../test/representa3d/ghost.c       compile-out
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

## Presupuesto de rendimiento (medido, verificado por el oráculo)

Terreno 64x64 regenerado = 0.026 ms (contrato ≤ 0.05), ruta 64 wp → 512
puntos = 0.005 ms (≤ 0.05), rebuild con índices 32x32 = 0.006 ms
(≤ 0.2), voxel 320x200 = 0.11 ms (≤ 4), LOD sin cambios = 0.00006 ms
(≤ 0.1), cero malloc, determinismo bit a bit. El draw es wireframe de
líneas + esferas: trivial para cualquier GPU, objetivo interno >=60 fps
equivalentes sobrado.

## Madurez autónoma: captura + oráculo de píxeles

El paquete de evidencia del registry se reproduce exacto con:

```bash
make test                   # oráculo headless: 63/63
make glshot                 # RAYLIB_HOME=/workspace/raylib-src-6
# (equivalente: LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu \
#  DISPLAY=:99 ./build/demo --shot ../../examples/representa3d/captura_final.png --frames 240)
python3 ../../test/representa3d/pixel_oracle.py ../../examples/representa3d/captura_final.png   # PIXEL_ORACLE_OK
```

La captura commiteada es `../../examples/representa3d/captura_final.png` (960x540, 240 frames):
terreno wireframe por fuente procedural (LOD), ruta Catmull-Rom amarilla
flotando sobre el valle, waypoints naranjas y HUD. El oráculo
(`../../test/representa3d/pixel_oracle.py`, solo stdlib) falla si la imagen es negra, sin
contenido, o si no ve terreno, ruta, waypoints ni HUD. Corrida completa
en `../../test/representa3d/ultima_corrida.log`.

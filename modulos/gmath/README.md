# gmath — álgebra lineal determinista unificada (núcleo, F0 #1)

El álgebra de TODO el motor: vec2/3/4, mat4, quat, AABB/OBB, plano, rayo
y esfera, en C99 puro, con semántica de valor y CERO malloc. Funciones
puras de sus argumentos: mismo input => mismo output byte a byte
(contrato Handmade Hero H2 — el replay bit-exacto del motor se apoya
aquí). Cada módulo deja de traer su álgebra propia.

## Uso mínimo (compila tal cual)

```c
#include "gmath.h"

GM_Vec3 p = { 1, 2, 3 };
GM_Quat q = GM_QuatFromAxisAngle((GM_Vec3){ 0, 1, 0 }, 3.14159f / 4);

GM_Mat4 model = GM_Mat4RotQuat(&q);
GM_Mat4 view  = GM_Mat4LookAt((GM_Vec3){ 0, 2, 8 }, (GM_Vec3){ 0, 1, 0 },
                              (GM_Vec3){ 0, 1, 0 });
GM_Mat4 proj  = GM_Mat4Persp(1.0472f, 800.0f / 480.0f, 0.1f, 100.0f);
GM_Mat4 vp    = GM_Mat4Mul(&proj, &view);
GM_Vec3 ndc   = GM_Mat4TransformPoint(&vp, p);

GM_OBB obb = { { 3, 1, 0 }, { 1, 1, 1 }, q };
GM_Ray  ray = { { 0, 1, 0 }, GM_Vec3Norm((GM_Vec3){ 1, 0, 0 }, NULL) };
float t;
if (GM_RayOBB(&ray, &obb, &t)) { /* GM_RayAt(&ray, t) es el impacto */ }
```

## Verificar

```sh
make test    # oráculo: 55/55 checks exactos + golden 65536 floats
             #          byte a byte + fuzz 20k + presupuestos con límite duro
make simd    # techo del catálogo: rutas SSE2 que DEBEN reproducir la
             #          golden byte a byte (equivalencia SIMD==escalar)
make ghost   # compile-out con -DGM_DISABLED
make asan    # ASan+UBSan limpio (presupuestos x20 bajo sanitizador)
make glshot  # demo visual + captura + oráculo de píxeles
```

## Contrato de determinismo (lo que los demás módulos pueden asumir)

- Column-major, `m[col*4 + row]`, v' = M·v, concat A-luego-B = B·A.
- Mano derecha; cámara mira -Z; quat (x,y,z,w) unitario.
- Plano n·p + d = 0 con n unitario; rayo con dir normalizado, t>=0 delante.
- Prohibido compilar el motor con `-ffast-math` (rompe IEEE-754 y el
  replay). Sin trig en la golden: solo operaciones exactas por IEEE
  (mul/add/div/sqrt), por eso la golden es portable entre builds.
- Errores como valores: `GM_Mat4Invert` singular => false + Identity;
  `GM_Vec3Norm(0)` => ok=false + cero; `GM_QuatSlerp` clampea t.
- La demo visual (`make glshot`) proyecta TODO con esta API; dos corridas
  dejan capturas byte a byte idénticas.

## Presupuesto medido (2026-12-17, sandbox, -O2, min de 10 tandas de 1000)

| Operación | Medido | Límite duro (oráculo) |
|---|---|---|
| mat4_mul | 0.000010 ms (10 ns) | 0.00012 ms |
| TransformPoint | 0.000003 ms | 0.00006 ms |
| quat_slerp | 0.000030 ms | 0.00020 ms |
| quat_toMat4 | 0.000004 ms | 0.00006 ms |
| ray_OBB | 0.000022 ms | 0.00010 ms |

Bajo ASan los límites se relajan ×20 (contrato a -O2 nativo, precedentes
gconf/gphys/procedural). SIMD: mat4_mul 5 ns medido con -DGM_SIMD=1.

## Límites honestos (v0.1)

- float32 únicamente (el motor es float por presupuesto; double solo
  como referencia analítica en tests).
- Sin RNG, sin colecciones, sin I/O, sin doble precisión, sin SIMD
  AVX/NEON (fuera del hardware objetivo Celeron 847; SSE2 es el techo
  del catálogo y ya está verificado).
- OBB: raycast y corners; SAT completo OBB-OBB queda para la unidad de
  colisión de gphys (no aquí: gmath no decide colisiones, da primitivas).

## Estructura

```
src/gmath.h        API pública (compile-out -DGM_DISABLED)
src/gmath_core.c   escalar canónico + rutas SSE2 equivalentes
../../examples/gmath/demo_visual.c "el laboratorio de álgebra" (--shot / make glshot)
../../test/gmath/test_gmath.c oráculo (55 checks + golden + fuzz + presupuestos)
../../test/gmath/goldens/     golden binaria commiteada
../../test/gmath/pixel_oracle.py  oráculo de píxeles de la captura
docs/DISENO.md     API y convenciones (escrito ANTES del código)
docs/REFERENCIAS.md  puerta 1: qué se tomó de dónde
CREDITS.md         atribución de conceptos
```

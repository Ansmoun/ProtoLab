# Particulas (modulo 1) — ProtoLab / ALFA

Motor de partículas 2D/3D: emisores-como-dato (cono, caja, rate+bursts,
curvas de vida) sobre un pool fijo y barato (puntos que no colisionan, como
en la época), con presupuesto duro, escalera de calidad y determinismo por
semilla. Nucleo puro que DECIDE + capa fina que DIBUJA.

## Uso minimo

```c
#include "rlpt.h"

RLPT_Init(20261215u);
RLPT_Emitter e = { 0 };
e.pos[0] = 480; e.pos[1] = 400;
e.dir[1] = -1.0f; e.speed = 40.0f;
e.rate = 25.0f; e.life0 = 1.6f; e.life1 = 2.4f;
e.size0 = 6.0f; e.size1 = 26.0f;
e.maxLive = 160;
int id = RLPT_AddEmitter(&e);

// por frame:
RLPT_Tick(dt);
RLPT_Draw2D(0);              // capa raylib (rlpt_raylib.h)
```

## Construir y probar

```bash
make test                  # oraculo determinista (92/92 + puente 7 + atractores 15)
make ghost                 # compile-out con -DRLPT_DISABLED
make bridge                # puente procedural -> partículas (solo API publica)
make r6                    # 10k partículas vivas sin pico de frame
make demo                  # raylib real (RAYLIB_HOME) — laboratorio
make demo STUB=1           # headless con stub (sandbox sin GPU)
make shot                  # demo + captura /tmp/particles_shot.png
make glshot                # captura commiteada + oráculo de píxeles (ver abajo)
```

## Madurez autónoma: captura + oráculo de píxeles

El paquete de evidencia del registry se reproduce exacto con:

```bash
make demo                  # RAYLIB_HOME=/workspace/raylib-src-6/src
DISPLAY=:99 make glshot
# (equivalente: LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu \
#  ./build/demo --shot ../../examples/particles/captura_final.png --frames 300)
python3 ../../test/particles/pixel_oracle.py ../../examples/particles/captura_final.png   # PIXEL_ORACLE_OK
```

La captura commiteada es `../../examples/particles/captura_final.png` (960x540, 300 frames de
"la forja"): el oráculo de píxeles (`../../test/particles/pixel_oracle.py`, solo stdlib)
falla si la imagen es negra, sin contenido, o si no ve la escena (fondo,
suelo, yunque) ni partículas brillantes vivas. La corrida completa queda
registrada en `../../test/particles/ultima_corrida.log`.

## Controles de la demo ("la forja")

| Tecla   | Accion                                             |
|---------|-----------------------------------------------------|
| ESPACIO | martillazo: burst de chispas (VORTEX en cadena) + trauma |
| R       | lluvia on/off                                       |
| F2/F3/F4| escalon de calidad 0/2/3 (presupuesto visible)      |
| F1      | escalon del overlay de Telemetria                   |

## F0 v0.4.0 — lo absorbido de la ficha alfa-AB (Irrlicht I1)

- **Cadena de afectores POR EMISOR** (addAffector como DATO, no callbacks):
  `RLPT_SetAffector(emisor, slot, &a)` con tipos ATTRACT (hacia un punto,
  fuerza + radio con caída lineal), VORTEX (tangencial en el plano XY,
  strength = rad/s) y DRAG (fricción extra). 4 slots por emisor, orden de
  slot fijo. El atractor GLOBAL de v0.3 sigue intacto.
- **Interpolación de spawn del emisor**: `RLPT_SetEmitterPos` guarda
  prev+curr; el spawn sale interpolado con la fracción del acumulador de
  caudal — chorro suave cuando el emisor se mueve (bit a bit idéntico a
  v0.3 con el emisor quieto).
- **Formas de emisión**: `e.shape` = RLPT_SHAPE_BOX (v0.3) / SPHERE
  (superficie uniforme) / RING (borde de disco perpendicular a dir).
- **Colisión con mundo por planos** (Doom/Quake punto-sólido, sin gphys):
  `RLPT_SetPlane(slot, &pl)` con normal/distancia, restitution (0 =
  desliza), friction y kill. 8 planos, orden de slot fijo.
- **`RLPT_DebugState`**: volcado canónico del estado (goldens byte a byte
  y twins de determinismo; solo verificación).

## Afectores globales (v0.3)

Atractor como dato: `RLPT_SetAttractor(slot, &a)` acelera las vivas hacia
un punto (fuerza + radio con caída lineal, 0 = infinito) en el paso fijo,
en orden de slot — determinista. 4 slots. Ver [docs/API.md](docs/API.md).

El pool se escala por compilación (`-DRLPT_MAX_PARTICLES=10240`, defecto
1024): la demo `make r6` sostiene 10k vivas sin pico de frame.

## Presupuesto MEDIDO (roadmap §5, sandbox, 2026-12-18)

- `RLPT_Tick` con **8200 vivas** + cadena de afectores + atractor global +
  plano de colisión: **0.49 ms** (mínimo de 1000 tandas de 10 ticks,
  banco `-DRLPT_MAX_PARTICLES=10240`, mediana estable 0.49-0.51 ms) ≤
  **0.80 ms** de la fila §5 (particles+gvfx, 8000 vivas). Verificado con
  `GT_Budget` (límite duro en el oráculo `make f0`).
- Contrato v0.1 intacto: 240 vivas / 4 emisores ≈ 0.0017 ms ≤ 0.05 ms.
- Cero malloc en rutas de frame (pool estático; ghost + oráculo).

## Verificación (protocolo 8 puertas)

```bash
make f0        # oraculo gtest: 50 exactos + golden byte a byte + fuzz 20k
make f0-asan   # ASan + UBSan limpio
make test      # suite completa (v0.3 intacta: 92+7+15 + F0)
make glshot    # demo raylib 6 real + captura + oraculo de pixeles
python3 ../../test/particles/pixel_oracle.py ../../examples/particles/captura_final.png
```

La captura commiteada (`../../examples/particles/captura_final.png`, 960x540, 270 frames de
"la forja" con martillazos scripted) muestra el vórtice de las chispas y
el rebote de la lluvia en el plano-suelo; el oráculo de píxeles verifica
fondo/suelo/yunque, partículas vivas, **anillo del vórtice** y **banda de
rebote**. Tres corridas consecutivas byte a byte idénticas. Corrida
completa en `../../test/particles/ultima_corrida.log` (2026-12-18).

## Dependencias declaradas (solo la DEMO, por API publica)

- **Telemetria (14)** — el demo se mide a si mismo (scope `particles_tick`).
- **Camara (3)** — el martillazo sacude via `RLC_Trauma()` (llamada del demo).
- El NUCLEO del modulo no depende de nada externo.

## Estructura

```
particles/
  src/rlpt.h          API publica (nucleo puro, seccion ghost)
  src/rlpt_core.c     decision: spawn/integracion/curvas/atractores/presupuestos
  src/rlpt_raylib.h   aplicacion: RLPT_Draw2D (2D) + lectura 3D
  ../../examples/particles/demo.c         "la forja" (humo en movimiento + vortice + lluvia que rebota)
  ../../examples/particles/demo_10k.c     escala R6: 10k vivas sin pico (make r6)
  ../../test/particles/              oraculo (core + atractores + puente + F0 gtest) + ghost + golden
  docs/               MOTOR (dos mundos), API, ROADMAP
  ESTADO.md           bitacora de unidades y madurez
  Makefile            test / f0 / f0-asan / ghost / bridge / r6 / demo / glshot / clean
```

Docs: [docs/MOTOR.md](docs/MOTOR.md) · [docs/API.md](docs/API.md) ·
[docs/ROADMAP.md](docs/ROADMAP.md) · [ESTADO.md](ESTADO.md)

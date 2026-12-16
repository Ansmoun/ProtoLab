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
#  ./build/demo --shot demo/captura_final.png --frames 300)
python3 tests/pixel_oracle.py demo/captura_final.png   # PIXEL_ORACLE_OK
```

La captura commiteada es `demo/captura_final.png` (960x540, 300 frames de
"la forja"): el oráculo de píxeles (`tests/pixel_oracle.py`, solo stdlib)
falla si la imagen es negra, sin contenido, o si no ve la escena (fondo,
suelo, yunque) ni partículas brillantes vivas. La corrida completa queda
registrada en `tests/ultima_corrida.log`.

## Controles de la demo ("la forja")

| Tecla   | Accion                                             |
|---------|-----------------------------------------------------|
| ESPACIO | martillazo: burst de chispas + trauma a la camara  |
| R       | lluvia on/off                                       |
| F2/F3/F4| escalon de calidad 0/2/3 (presupuesto visible)      |
| F1      | escalon del overlay de Telemetria                   |

## Afectores (v0.3)

Atractor como dato: `RLPT_SetAttractor(slot, &a)` acelera las vivas hacia
un punto (fuerza + radio con caída lineal, 0 = infinito) en el paso fijo,
en orden de slot — determinista. 4 slots. Ver [docs/API.md](docs/API.md).

El pool se escala por compilación (`-DRLPT_MAX_PARTICLES=10240`, defecto
1024): la demo `make r6` sostiene 10k vivas sin pico de frame.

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
  demo/demo.c         "la forja" (humo + chispas + lluvia)
  demo/demo_10k.c     escala R6: 10k vivas sin pico (make r6)
  tests/              oraculo determinista (core + atractores + puente) + ghost
  docs/               MOTOR (dos mundos), API, ROADMAP
  ESTADO.md           bitacora de unidades y madurez
  Makefile            test / ghost / bridge / r6 / demo / shot / clean
```

Docs: [docs/MOTOR.md](docs/MOTOR.md) · [docs/API.md](docs/API.md) ·
[docs/ROADMAP.md](docs/ROADMAP.md) · [ESTADO.md](ESTADO.md)

# Camara (modulo 3) — ProtoLab / ALFA

Sistema de tomas de direccion de fotografia: varias camaras virtuales, cortes
secos o fundidos parametrizados, shake por trauma² y handheld determinista.
Nucleo puro que DECIDE (C99, sin raylib, sin malloc, determinista) + capa fina
que APLICA a `Camera2D`/`Camera3D` de raylib.

## Uso minimo

```c
#include "rlc.h"

RLC_Init();
int wide  = RLC_AddShot2D("wide",  480, 270, 1.0f, 0.0f);
int close = RLC_AddShot2D("close", 700, 380, 2.0f, 0.0f);
RLC_Handheld(close, 1);
RLC_Go(wide, 0);            // arranque en corte

// por frame:
RLC_Tick(GetFrameTime());
RLC_Apply2D(&cam);          // capa raylib (rlc_raylib.h)
```

## Construir y probar

```bash
make test    # oraculo determinista (38+26+11+41+7 + F0 85 checks + coste)
make ghost   # compila el modulo fuera con -DRLC_DISABLED
make demo    # requiere raylib + display (en laboratorio)
make glshot  # demo visual autonoma: corre 240 frames headless (xvfb+llvmpipe),
             # captura glshot.png y la verifica con el oraculo de pixeles
```

Presupuesto de rendimiento (medido 2026-12-18, gcc -O2, límites duros del
oráculo F0): **0.00001 ms/tick** con follow 3D activo (contrato general
<= 0.01 ms/tick con 16 tomas), **FrustumSphere 0.00004 ms** (<= 0.0002) y
**StackPush 0.00000 ms** (<= 0.0001); holgura ASan x10 documentada.

## v0.4.0 (pase F0): follow 3D + frustum + stacking

- **Follow 3D exponencial** (`RLC_Follow3D`): la toma persigue un objetivo
  con `p += (t-p)*(1-exp(-speed*dt))` por eje ANTES del blend/shake; id -1
  apaga, no-op en tomas 2D y en tomas inactivas (estilo Cinemachine Body).
- **Frustum completo** (`RLC_Frustum`/`RLC_FrustumSphere`): 6 planos
  analíticos [a,b,c,d] con |n|=1 de la toma 3D ACTIVA (transformada final
  tras blend/shake/handheld, aspecto 4:3, near 0.1 / far 100); clasificación
  de esferas 1 dentro / 0 interseca / -1 fuera; 2D activo => 0 planos.
- **Stacking** (`RLC_StackPush/Count/At/Clear`): N vistas ordenadas del
  mismo frame con viewport Q8, inserción estable por `orden` (empates
  conservan orden de push), tope 8, rechaza id inexistente y rect vacío.

El oraculo de pixeles (`../../test/camera/pixel_oracle.py`, stdlib pura: decodificador
PNG con zlib+struct) exige escena visible: fondo del cielo, actor dorado,
cartel de Telemetria y suelo de losetas presentes y 0% de pixeles negros
(pantalla negra = captura rota). La captura de evidencia commiteada es
`../../examples/camera/captura_final.png` (producida por `make glshot`, verificada contra
ella misma con el oraculo); resumen en `../../test/camera/ultima_corrida.log`.

## Controles de la demo ("el plato")

| Tecla   | Accion                                        |
|---------|-----------------------------------------------|
| 1/2/3   | corte seco a la toma (wide/close/dutch)       |
| B       | fundido de 1 s a la toma siguiente            |
| ESPACIO | trauma +0.8 (shake proporcional a trauma²)    |
| H       | handheld on/off de la toma activa             |
| WASD    | mueve la toma activa                          |
| 4       | toma 3D cine3d: follow del actor + stack + culling por frustum (también `--mode3d`) |
| F1      | escalon de calidad del overlay de Telemetria  |

## Dependencias declaradas

- **Telemetria (14)** — solo la DEMO (medirse a si misma por API publica:
  `telemetry/src/rlt.h` + `rlt_raylib.h`, scope `camera_tick`). El nucleo
  del modulo no depende de nada externo.

## Estructura

```
camera/
  src/rlc.h          API publica (nucleo puro, con seccion ghost)
  src/rlc_core.c     decision: tomas, blends, trauma², handheld
  src/rlc_raylib.h   aplicacion: RLC_Apply2D / RLC_Apply3D
  ../../examples/camera/demo.c        "el plato" (medida con Telemetria por API)
  ../../test/camera/             oraculo determinista + ghost + compare-ready
  docs/              MOTOR (dos mundos), API, ROADMAP
  ESTADO.md          bitacora de unidades y madurez
  Makefile           test / ghost / demo / clean
```

Docs: [docs/MOTOR.md](docs/MOTOR.md) · [docs/API.md](docs/API.md) ·
[docs/ROADMAP.md](docs/ROADMAP.md) · [ESTADO.md](ESTADO.md)

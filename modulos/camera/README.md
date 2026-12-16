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
make test    # oraculo determinista (38/38 checks + coste medido)
make ghost   # compila el modulo fuera con -DRLC_DISABLED
make demo    # requiere raylib + display (en laboratorio)
make glshot  # demo visual autonoma: corre 240 frames headless (xvfb+llvmpipe),
             # captura glshot.png y la verifica con el oraculo de pixeles
```

Presupuesto de rendimiento: **0.00007 ms/tick** con las 16 tomas activas
(trauma + handheld incluidos); contrato declarado <= 0.01 ms/tick.

El oraculo de pixeles (`tests/pixel_oracle.py`, stdlib pura: decodificador
PNG con zlib+struct) exige escena visible: fondo del cielo, actor dorado,
cartel de Telemetria y suelo de losetas presentes y 0% de pixeles negros
(pantalla negra = captura rota). La captura de evidencia commiteada es
`demo/captura_final.png` (producida por `make glshot`, verificada contra
ella misma con el oraculo); resumen en `tests/ultima_corrida.log`.

## Controles de la demo ("el plato")

| Tecla   | Accion                                        |
|---------|-----------------------------------------------|
| 1/2/3   | corte seco a la toma (wide/close/dutch)       |
| B       | fundido de 1 s a la toma siguiente            |
| ESPACIO | trauma +0.8 (shake proporcional a trauma²)    |
| H       | handheld on/off de la toma activa             |
| WASD    | mueve la toma activa                          |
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
  demo/demo.c        "el plato" (medida con Telemetria por API)
  tests/             oraculo determinista + ghost + compare-ready
  docs/              MOTOR (dos mundos), API, ROADMAP
  ESTADO.md          bitacora de unidades y madurez
  Makefile           test / ghost / demo / clean
```

Docs: [docs/MOTOR.md](docs/MOTOR.md) · [docs/API.md](docs/API.md) ·
[docs/ROADMAP.md](docs/ROADMAP.md) · [ESTADO.md](ESTADO.md)

# ProtoLab — audio (módulo 16: Audio)

Capa fina de audio para raylib: **el núcleo DECIDE la mezcla** (buses,
presupuesto de voces con robo por prioridad, espacialización 2D/3D con la
misma fórmula, ducking, rotación de música) y **el backend la APLICA**
(raylib/miniaudio, que ya es maduro y no se reimplementa). El núcleo es C99
puro, sin raylib, sin malloc, tick determinista — testeable headless con
números exactos.

Fusión de los dos mundos y decisiones: [docs/MOTOR.md](docs/MOTOR.md)

```
src/rla.h          API publica del nucleo (decide, no genera)
src/rla_core.c     nucleo: buses, voces/prioridades, espacial, ducking, playlist
src/rla_raylib.h   capa fina: bind de Sound/Music y aplicacion de efectivos
demo/demo.c        "el laberinto sonoro": oyente-jugador, NPC orbital, ping,
                   musica opcional; SE MIDE con Telemetria (14) por API
tests/test_core.c  30 checks deterministas (numeros exactos, sin device)
tests/ghost.c      modo fantasma (-DRLA_DISABLED)
```

## Uso (solo invocando funciones)

```c
#include "rla.h"

RLA_Init(16);                              // presupuesto de voces
RLA_SetBusVolume(RLA_BUS_MUSIC, 0.6f);
RLA_SetListener(x, y, 0, RLA_DIM_2D);      // o DIM_3D con SetListenerRight
RLA_SetSpatial(320.0f, RLA_ROLL_LINEAR, 0.03f);
RLA_Duck(RLA_BUS_SFX, RLA_BUS_MUSIC, 0.6f, 0.3f, 1.2f);

// por frame:
RLA_Tick(dt);
    int v = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 1.0f, sx, sy, 0);
    RLA_Eff e; RLA_GetEffective(v, &e);    // el backend aplica e.gain/e.pan
    int t = RLA_CurrentTrack();            // playlist del nucleo
```

Con `-DRLA_DISABLED` el módulo no existe (mismo patrón que Telemetría).

## Backend raylib (`src/rla_raylib.h`)

```c
Sound s = LoadSound("assets/ping.wav");
int v = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 0.9f, x, y, 0);
RLAB_Bind(v, s); RLAB_Play(v);             // arranca y aplica el efectivo
// por frame, tras RLA_Tick: RLAB_Apply(v) para cada voz viva
// musica: RLAB_MusicSet(m) + RLAB_MusicTick() (rota con RLA_NextTrack)
```

## Build

```bash
make test                  # 30 checks + modo fantasma (headless, sin device)
make demo                  # requiere raylib + assets/ (entorno del laboratorio)
```

Estado: [ESTADO.md](ESTADO.md) · API: [docs/API.md](docs/API.md) · Fases: [docs/ROADMAP.md](docs/ROADMAP.md)

**Dependencias declaradas**: ninguna en el núcleo. El DEMO consume
**Telemetría (14) por su API pública** (`-I../telemetry/src`, regla en el
Makefile; se llama, nunca se copia). Assets del demo (`assets/*.wav`,
opcional: sin ellos el demo corre en silencio, sin fallo) no viven en el
repo del laboratorio.

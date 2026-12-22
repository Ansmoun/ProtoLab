# ProtoLab — audio (módulo 16: Audio)

Capa fina de audio para raylib: **el núcleo DECIDE la mezcla** (buses,
presupuesto de voces con robo por prioridad, espacialización 2D/3D con la
misma fórmula, ducking, rotación de música) y **el backend la APLICA**
(raylib/miniaudio, que ya es maduro y no se reimplementa). El núcleo es C99
puro, sin raylib, sin malloc, tick determinista — testeable headless con
números exactos.

Fusión de los dos mundos y decisiones: [docs/ENGINE.md](docs/ENGINE.md)

```
src/rla.h          API publica del nucleo (decide, no genera)
src/rla_core.c     nucleo: buses, voces/prioridades, espacial, ducking, playlist
src/rla_raylib.h   capa fina: bind de Sound/Music y aplicacion de efectivos
../../examples/audio/demo.c        "el laberinto sonoro": oyente-jugador, NPC orbital, ping,
                   musica opcional; SE MIDE con Telemetria (14) por API
../../test/audio/test_core.c  34 checks deterministas (numeros exactos, sin device)
../../test/audio/test_f0.c    oracle F0 v0.4: 24 checks (capas + low-pass Q8) + golden
../../test/audio/ghost.c      modo fantasma (-DRLA_DISABLED)
```

## v0.4.0 (pase F0, 2026-12-18) — ficha del catálogo cerrada

- **Música dinámica por capas**: `RLA_SetLayers(n≤4)` + pesos con fade
  determinista (`RLA_FADE_RATE`: recorrido completo en 1 s); voces
  adscritas con `RLA_PlayLayer`; orden del contrato
  bus→capa→duck→espacial→cuantizar, testado con números exactos.
- **Low-pass por distancia como DATO**: `RLA_Eff.lowpass_q8`
  (0=filtrado total, 255=paso completo, truncado); decisión del núcleo
  con el filtro activado, el backend la aplica cuando el driver exponga
  filtros. OFF (default) = 255 siempre (compat).

**Coste medido (sandbox, -O2, 2026-12-18)**: Tick 32 voces + 4 capas +
filtro 0.00020 ms/tick (límite propio 0.0005, duro en el oráculo).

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
make test                  # 30 core + 9 puente + 29 rutas + fantasma (headless)
make glshot                # demo autónoma: --shot bajo Xvfb/GL 3.3 + oráculo
                           # de píxeles (sin device, degrada a silencio)
make demo                  # raylib + assets/ (entorno del laboratorio)
make bench                 # (núcleo) coste medido en el oráculo: ver abajo
```

**Coste medido (núcleo, -O2)**: 0.00010 ms/tick con 32 voces (contrato
≤ 0.02 ms; ~200× de margen), cero malloc por tick. Reproducido por el
propio oráculo (`make test`, línea "coste medido").

**Demo visual autónoma**: `make glshot` corre "el laberinto sonoro" con
raylib 6 real bajo GL 3.3 (llvmpipe/Xvfb) y verifica la captura con
`../../test/audio/pixel_oracle.py`: fondo y muros del laberinto, NPC orbital verde en
su posición determinista y overlay de Telemetría (0% negro). Sin device de
audio el módulo degrada a silencio por diseño.

Estado: [STATUS.md](STATUS.md) · API: [docs/API.md](docs/API.md) · Fases: [docs/ROADMAP.md](docs/ROADMAP.md)

**Dependencias declaradas**: ninguna en el núcleo. El DEMO consume
**Telemetría (14) por su API pública** (`-I../telemetry/src`, regla en el
Makefile; se llama, nunca se copia). Assets del demo (`assets/*.wav`,
opcional: sin ellos el demo corre en silencio, sin fallo) no viven en el
repo del laboratorio.

## Síntesis code-first (`rla_synth.h`)

```c
RLA_SynthClip clip;
RLA_SynthSweep(&clip, 0.1f, 880.0f, 260.0f, RLA_SYNTH_SQUARE, 0.25f);
uint8_t wav[44 + RLA_SYNTH_MAX_SAMPLES * 2];
int n = RLA_SynthWav(&clip, wav, sizeof wav);
```

PCM16 mono a 22050 Hz con sweep/noise/chime, encoding RIFF/WAVE y
limiter HIT/DIE/XP con dt inyectado. Sin malloc: el caller proporciona
el buffer. `make test` incluye 3027 checks de síntesis y `make asan` los
repite con ASan/UBSan.

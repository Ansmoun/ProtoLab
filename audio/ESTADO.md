# ESTADO — ProtoLab/audio (módulo 16)

- Sesión ALFA 2026-12-15 (inicio 02:51 UTC). Módulo anterior: Telemetría (14)
  cerrada en su mejor estado posible este entorno (ver telemetry/ESTADO.md).
- v0.1.0 — UNIDAD 1 verde: núcleo de decisión de mezcla.
  - `src/rla.h` API pública: buses (volumen/mute), presupuesto de voces con
    **robo por prioridad** (empate: la más vieja; rechazo si el nuevo es de
    menor prioridad), espacialización 2D/3D con la MISMA fórmula (falloff
    lineal / lineal-clamped elegible, suelo minGain, pan por lateral),
    ducking parametrizado (amount/attack/release), cuantización retro
    opcional (PSG 16 niveles), rotación de música determinista, compile-out
    `-DRLA_DISABLED`.
  - `tests/test_core.c`: **30/30 checks ok** (números exactos; detectó 2
    decisiones mal sembradas antes del commit: el suelo minGain anulaba el
    silencio del modelo LINEAR, y el ataque del ducking no era "tiempo hasta
    el amount completo").
  - **Coste medido: 0.00009 ms/tick con 32 voces** (restricción ≤ 0.02 ms;
    ~220× de margen). Cero malloc. docs/MOTOR.md (dos mundos) ANTES de
    programar; docs/API.md completa con decisiones y errores comunes.
  - Pendiente (siguiente unidad): capa fina raylib `rla_raylib.h` (aplicar
    efectivos con SetSoundVolume/Pan + streams), demo de audio con escena
    2D/3D, y validación real en el entorno del laboratorio (aquí no hay
    device ni raylib: mismo bloqueo de entorno que Telemetría, documentado).
- v0.2.0 — UNIDAD 2 verde: capa fina raylib + demo "el laberinto sonoro".
  - `src/rla_raylib.h`: RLAB_Bind/Play/Apply aplican los efectivos del
    núcleo (SetSoundVolume/Pan); música por RLAB_MusicSet/MusicTick con
    rotación vía RLA_NextTrack y hook del consumidor (nombre→archivo).
  - `demo/demo.c`: oyente-jugador (WASD), NPC orbital con voz AMBIENT que
    demuestra pan/falloff en vivo, ping SFX, ducking declarado
    (SFX→MUSIC), música OPCIONAL (sin assets corre en silencio, sin fallo
    — límite honesto). **Primera composición entre módulos del laboratorio:
    el demo se mide a sí mismo con Telemetría (14) por su API pública**
    (scopes input/audio_mix/render + overlay con F1; dependencia declarada
    en el README y en el Makefile).
  - Validado contra stub de raylib con audio: compila sin warnings, enlaza,
    corre y captura (`--shot`); `make test` sigue 30/30.
  - Pendiente (modo cierre del módulo): validación con AUDIO REAL en el
    entorno del laboratorio (device + assets), igual que Telemetría.
- v0.3.0 — UNIDAD 3 verde: docs/ROADMAP.md (4 fases; Fase 3 = validación con
  audio real en laboratorio, bloqueada por entorno como en Telemetría).

## Estado de madurez del módulo (regla de la orden admin)

- Oráculo en verde: **SÍ** (30/30 checks con números exactos + modo fantasma).
- Parametrización probada: **SÍ** (volumen/mute por bus, presupuesto de
  voces, dos modelos de falloff + minGain, ducking amount/ataque/liberación,
  cuantización PSG opcional, playlist — todo con test de números exactos).
- Doc al día: **SÍ** (MOTOR dos-mundos antes del código, API con decisiones,
  ROADMAP, README con dependencia declarada).
- Demo sólida: **validada contra stub (0 warnings, corre, captura)**; la
  corrida con device real queda **BLOQUEADA POR ENTORNO** (sin audio device
  ni raylib ni sudo en este sandbox). Acción para el COORD/admin: `make demo`
  en el laboratorio con `assets/` (ping_a/b.wav, paso.wav, track0-2.wav
  opcionales).



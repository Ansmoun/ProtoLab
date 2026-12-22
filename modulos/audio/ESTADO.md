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
  - `../../test/audio/test_core.c`: **30/30 checks ok** (números exactos; detectó 2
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
  - `../../examples/audio/demo.c`: oyente-jugador (WASD), NPC orbital con voz AMBIENT que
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
- Demo sólida: **SÍ con raylib 6 real (RLSW software + Xvfb)** — ver
  DOBLE PASADA abajo. La salida de AUDIO por device real (altavoces) sigue
  como acción para el COORD/admin en el laboratorio con `assets/`.

## DOBLE PASADA (orden COORD U56/U57) — con números

- Setup U56 ejecutado (raylib 6.2 real RLSW + Xvfb; parche aplicado a mano,
  FLAG_VSYNC_HINT fuera del camino software).
- PRIMERA pasada (headless): oráculo completo re-corrido — **30/30
  checks**, ghost ok, **coste 0.00010 ms/tick** con 32 voces (contrato
  ≤ 0.02 ms).
- SEGUNDA pasada (raylib real): demo `--shot --frames 240` corre limpia
  (EXIT 0, sin device de audio el módulo degrada a silencio como está
  diseñado) y la captura PNG verificada por análisis de píxeles (escena
  del laberinto + overlay presentes). Ajustes: FLAG_VSYNC_HINT quitado
  (mismo segfault software que en Cámara/Telemetría) y `<stdlib.h>`.
- Re-lectura contra la doc: API usada = API docada; dependencia declarada
  (Telemetría por API pública, solo en demo).



ACUSE [R01] (ALFA) - 2026-12-15 ~03:50 UTC - visto [P01]/[P02] - doble pasada hecha y documentada arriba: 30/30, coste 0.00010 ms/tick; demo real EXIT 0

## UNIDAD puente — Mazo → Audio (2026-12-15)

- **Qué**: composabilidad SOLO API pública: los eventos del mazo
  procedural (distancia entre centros de sala, entrada a sala nueva,
  amenaza en la sala del jugador) mueven la espacialización, la playlist
  y el ducking del núcleo de audio. Oráculo nuevo
  `../../test/audio/test_bridge_dungeon.c`, integrado en `make test`.
- **Evidencia**: puente 9/9 PASS — falloff lineal EXACTO entre salas
  (0.731 == 1−d/40), sala lejana suena más bajo (0.631 vs 0.731), la
  entrada a cada sala avanza la pista (8 entradas → pista 2 de 3), el
  peligro hace ducking (0.254 → 0.119) y la música recupera EXACTAMENTE
  su base al pasar (0.254), determinismo bit a bit. Oráculo base 30/30.
- **Dependencia declarada**: `procedural` (API pública; solo este oráculo).

## Sonda A1 (ALFA, j4, M2-5 BACKLOG): 2 buses con mute independiente

`../../examples/audio/a1_sonda.c` (make a1): criterio A1 del MANIFIESTO-PARIDAD sobre el
núcleo headless — MUSIC (0.6) y SFX (0.8) con volúmenes por bus medidos
por RLA_GetEffective tras Tick; mute de MUSIC no toca SFX y viceversa;
unmute restaura el valor exacto del bus. Semántica documentada: el mute
de MASTER no es jerárquico (no propaga a buses hijos, solo afecta voces
EN el bus MASTER). Salida determinista ×2 (diff vacío), ASan+UBSan
limpio, oráculo 9/9 del puente intacto.
- v0.4.0 — UNIDAD B1 verde (BRAVO, jornada 4, 2026-12-16): rutas de bus
  (grafo de grupos) + demo del manifiesto A1 sobre gmotor.
  - `src/rla.h` + `rla_core.c`: `RLA_SetBusRoute/RLA_GetBusRoute` — cada
    bus enruta por un bus padre (defecto: todo → MASTER; MASTER cima).
    El gain efectivo multiplica la cadena completa y un mute en cualquier
    eslabón silencia: volumen por grupo + mute independiente (criterio A1
    del manifiesto: "2 buses con mute independiente"). `SetBusRoute`
    rechaza ciclos, auto-rutas, fuera de rango y padres para MASTER.
  - Oráculo nuevo `../../test/audio/test_bus_route.c`: **29/29 checks con números
    exactos** (cadena SFX 0.25 × MASTER 0.5 = 0.125 exacto; mute/unmute
    recupera EXACTO; sub-grupo AMBIENT→MUSIC; detach a cima; 5 rechazos;
    gemelos bit a bit). `make test` completo: ghost + 30/30 core + 9/9
    puente + 29/29 rutas.
  - Demo-oráculo `../../examples/audio/demo_bus_gmotor.c` (× gmotor, bucle determinista
    120 frames): frame 30 MASTER 0.5 en vivo (baja ambas voces), frame 60
    mute SOLO SFX (MUSIC sigue a 0.5 — mute independiente), frame 90
    desmute con recuperación EXACTA. **15/15 checks** + gemelos memcmp.
    Compuesta SOLO por APIs públicas de audio y gmotor.
  - ASAN+UBSAN limpio (test y demo); build 0 warnings; coste medido
    **0.00012 ms/tick con 32 voces** (contrato ≤ 0.02 ms, ~170× de
    margen). Modo fantasma actualizado a la API nueva (compile-out ok).
  - docs/API.md: sección "Rutas de bus" + decisión de diseño ampliada.

## Demo visual autónoma + verificación de madurez (BRAVO, 2026-12-17)

Protocolo de madurez autónoma aplicado a audio:

- `make glshot`: "el laberinto sonoro" con raylib 6 real (GL 3.3 core,
  llvmpipe/Xvfb) y captura verificada por `../../test/audio/pixel_oracle.py` (stdlib
  pura): fondo (18,20,28) dominante, muros (40,44,58), NPC orbital verde
  en su posición determinista del frame 240 y overlay de Telemetría —
  0.0000 negro. Sin device de audio el módulo degrada a silencio por
  diseño (límite honesto ya docado).
- Oráculo completo re-corrido: core 30/30 + puente 9/9 + rutas 29/29 +
  a1 15/0; ASan+UBSan limpio en core, puente y rutas.
- Makefile: libs X11/GL con fallback al sistema si no existe el árbol
  x11root (patrón fps/postfx/gphys); coste del núcleo docado en README.
- La salida real por altavoces sigue como validación opcional del admin
  con `assets/` (el flujo de madurez no depende de ella).

Estado: CANDIDATO (a la espera del COORD) con demo autónoma verificable.


## 2026-12-18 — v0.4.0: F0 cerrado (ficha del catálogo §1.1)

**Alcance**: música dinámica por capas (4 máx, fade determinista a ritmo
fijo, voces adscritas, orden de multiplicación bus→capa→duck→espacial
como parte del contrato) y low-pass por distancia como DATO (Q8 en
RLA_Eff; la decisión es del núcleo, la aplicación del backend cuando el
driver exponga filtros — deuda declarada del ROADMAP propio).

**Decisiones**: la capa vive en la VOZ (no en el bus) para no romper el
grafo de rutas ya testeado; el peso de capa multiplica tras el bus y
antes del ducking; `RLA_Eff` gana campo al FINAL (compat fuente con los
tests v0.3); presupuesto con holgura ASan ×10 documentada (patrón gworld).
El streaming OGG sigue siendo de miniaudio (MOTOR §79); el contrato
Stream único será el de gassets (L22), no se duplica.

**Evidencia**: oráculo 24/0 con golden FNV 3884886808 byte a byte, suite
v0.3 intacta (34+9+29+15 + ghost), ASan/UBSan limpio, presupuesto duro
(Tick 32v+4capas 0.00020 ms ≤ 0.0005), glshot PIXEL_ORACLE_OK con capas
(tensión sigue al NPC) y filtro activos. Detalle en docs/DISENO.md y
../../test/audio/ultima_corrida.log.

## Extensión síntesis code-first

- `rla_synth.h/c`: sweep/noise/chime PCM16 a 22050 Hz, WAV RIFF y
  limiter HIT/DIE/XP con dt inyectado. Sin malloc.
- Verificado: `make test` 3027 checks de synth + suite completa y
  `make asan` limpios.

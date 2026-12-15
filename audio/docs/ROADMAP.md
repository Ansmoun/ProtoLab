# ROADMAP — Audio (módulo 16): de v0.1 a motor completo

Restricción maestra: **tick del núcleo con 32 voces ≤ 0.02 ms** (medido:
0.00009–0.00012 ms, margen >160×). Cero malloc en el camino caliente.

## FASE 1 — Núcleo de decisión (v0.1.0) — COMPLETA

- Buses (volumen/mute), presupuesto de voces con robo por prioridad,
  espacialización 2D/3D compartida (falloff lineal/clamped + minGain, pan
  por lateral), ducking amount/attack/release, cuantización PSG opcional,
  playlist determinista, compile-out `-DRLA_DISABLED`.
- Aceptación (cumplida): 30/30 checks con números exactos; coste medido.

## FASE 2 — Capa fina raylib y demo (v0.2.0) — COMPLETA

- `rla_raylib.h`: bind de Sound/Music, aplicación de efectivos, música con
  playlist del núcleo y hook de rotación.
- Demo "el laberinto sonoro": oyente-jugador, NPC orbital (pan/falloff en
  vivo), ping SFX, ducking, música opcional; se mide con Telemetría (14)
  por su API pública (primera composición entre módulos del laboratorio).
- Aceptación (cumplida en sandbox): compila sin warnings, enlaza, corre y
  captura contra stub con audio.

## FASE 3 — Validación con audio real (v1.0.0) — PENDIENTE DEL ENTORNO

En el laboratorio (device + assets): escuchar el pan del NPC orbital
cruzando la pantalla, el ducking al disparar el ping, la rotación de
playlist, y medir el tick en Celeron 847. El sandbox no tiene device de
audio ni raylib (sin sudo); la lógica está verificada con números exactos.

## FASE 4 — Extensiones tras v1.0 (solo si un módulo las consume)

- Efectos por bus (low-pass por distancia) — exige shaders del backend.
- Varias playlists (exploración/combate) con transición parametrizada.
- Oclusión acústica por geometría (colaboraría con Físicas/Carga 3D por API).
- La estética tracker (módulos de patrón) como generación de música, si el
  ecosistema la pide: es un módulo distinto, no este.

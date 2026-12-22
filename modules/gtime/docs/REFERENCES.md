# gtime — REFERENCIAS (puerta 1, estándar roadmap §3.1)

Qué se estudió, qué se adopta, qué se descarta. Complementa
`docs/ENGINE.md` (fusión de motores v0.1.0); este archivo lo firma bajo
el estándar de las 8 puertas del roadmap.

## Fichas del cuartel estudiadas

| Fuente | Qué miraba | Qué adopta gtime |
|---|---|---|
| `godot` (Engine.time_scale, SceneTreeTimer; clon shallow MIT) | escalado global de tiempo y timers de escena | El escalado POR CAPAS es la generalización de time_scale: la capa 0 (master) ES la escala global; los SceneTreeTimer de Godot son nuestros timers de capa (delta continuo, no cuantizado). |
| `defold` (D36 job system con time-limit) | presupuesto de tiempo por frame | La guardia anti-espiral (cap de pasos) es el presupuesto de la simulación: si el frame no da, se descarta excedente — ralentizar, nunca morir. |
| `phaser` (PH18 cola de updates) | orden de actualización | Orden determinista de actualización: capas en orden fijo de creación, timers/alarms/tweens en fases separadas del tick. |
| `handmade-hero` (H2 replay determinismo) | RNG sembrado y replay bit-exacto | CERO reloj del sistema: `GTM_Tick(w, dt)` es la única puerta de tiempo. Dos mundos con la misma secuencia de dt son bit a bit iguales (memcmp en el oráculo F-gemelos). |
| `verificacion/*` (práctica de la casa) | oráculos con números exactos | Fuzz 50k con gtest (nuevo): invariants de capas/timers/tweens bajo 50 mil operaciones LCG; golden del estado final de contadores. |

## Modelos documentados en docs/ENGINE.md (ya en v0.1.0)

- Fiedler "Fix Your Timestep": acumulador + cap + descarte (adoptado);
  time smoothing con media móvil (descartado: complejidad sin beneficio
  determinista).
- GameMaker: convención literal de timers/alarms (`-1` = infinito/
  apagada, disparo al llegar a 0) (adoptado).
- Unity: timeScale global (adoptado y generalizado a capas).
- Penner: curvas de easing back/elastic/bounce (adoptadas, 13 curvas).

## Qué se descarta y por qué

- **Time smoothing de Fiedler** (ver ENGINE.md §1): rompe la
  reproducibilidad bit a bit.
- **Reloj de red en F0** (hueco del roadmap §1.1): es la fase F6;
  no se mete aquí para no inflar la API antes de gnet.
- **Float time para la simulación**: la simulación vive en pasos fijos
  contados (u64); el float solo en tiempos de capa de presentación.

## Licencias

Cero código externo. Conceptos de Godot (MIT), Defold (MIT), Phaser
(MIT) y Handmade Hero (spec pública, sin código).

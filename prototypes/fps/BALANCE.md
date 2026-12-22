# BALANCE — prototypes/fps (O-F6, medido con `make balance` / demo_balance.c)

## Escalera de armas del jugador (ARMS), bot de 100 hp, puntería perfecta

| tier | arma        | dmg | cadencia (s) | alcance | cono (°) | TTK (s) |
|---|---|---|---|---|---|---|
| 0    | rifle       | 25  | 0.15 | 40 | 4.0 | 0.45 |
| 1    | smg         | 18  | 0.10 | 34 | 5.0 | 0.50 |
| 2    | escopeta    | 60  | 0.90 | 22 | 9.0 | 0.90 |
| 3    | ligera      | 34  | 0.30 | 50 | 3.5 | 0.60 |
| 4    | cañón final | 90  | 1.20 | 60 | 3.0 | 1.20 |

TTK = (hits-1) × cadencia con hits = ceil(100/dmg). El cañón final es
lento a propósito: matar con él es la victoria, no el grinding.

## Bot contra jugador (100 hp), media de 5 semillas, bot en combate

| Dificultad | aimErr (°) | reacción (s) | hitProb | velocidad | TTK medio (s) |
|---|---|---|---|---|---|
| EASY   | 9.0  | 0.55 | 0.35 | 4.2 u/s | **7.95** |
| NORMAL | 5.0  | 0.32 | 0.50 | 5.0 u/s | **5.38** |
| HARD   | 2.5  | 0.18 | 0.68 | 5.6 u/s | **4.06** |

Orden verificado por el arnés: TTK(EASY) > TTK(NORMAL) > TTK(HARD);
sale con error si se rompe. El jugador tiene TTK 0.45–0.50 s con las
dos primeras armas: el humano debe ganar el 1v1 directo contra EASY y
NORMAL si apunta bien; HARD (4.06 s) castiga el error.

## Regla

Cualquier cambio de dmg/cadencia/aimError/reactSec/hitProb se mide aquí
antes de pushear: `make balance` debe seguir en verde y esta tabla se
actualiza en el mismo commit.

## Ronda 7 — alcance y vista (2026-12-17)

Diagnóstico: el hitscan del jugador NUNCA estuvo corto (verificado con
harness headless: pistola/rifle/LMG pegan a 95 m, sniper a 130, sobre un
mapa de 40x40). Lo que se sentía como "alcance corto" era
`FPS_BOT_VIEW_DIST = 22 m`: los bots quedaban ciegos a media arena (no
ven, no cazan, no disparan más allá) — la mitad del mapa era zona muerta.

Referencias (leídas del código, ver modules/ia/docs/ANALISIS-BOTS-Q3-HL.md):
- Quake 3 `BotFindEnemy`: radio de vista `900 + alertness*4000` unidades
  (≈27-148 m) — la vista se ABRE cuando hay combate.
- Quake 3 y AssaultCube NO usan corte duro de alcance de arma: el alcance
  efectivo emerge del spread angular y del enganche visual de los bots.

Cambios:
- Vista de bots: 30 m en calma, 80 m (toda la arena) cuando está
  alertado — porte del modelo Q3 de radio por alerta.
- SMG 80→110 m, escopeta 30→45 m (sin corte duro perceptible; el spread
  ya limita el alcance efectivo).
- Test anti-wallhack rehecho con muro completo (la vista 80 m hacía
  visible al jugador en el mapa abierto anterior).

Verificación: `make test` y `make asan` VERDE, golden intacto,
`evoluciona` determinista (genoma sin cambios). Harness: bot a 30 m con
LOS ahora compromete (vida 100→45 en 6 s).

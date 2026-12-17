# INTEGRACION — contrato para la capa visual (carril BETA)

La integración visual 3D (O-F5) se cede a BETA: este sandbox no tiene
raylib ni stack gráfico. El núcleo (`src/fps_core.[ch]`) es C99 puro,
determinista y sin dependencias: se compila y enlaza tal cual contra la
fachada gmotor/representa3d. Este documento define el contrato mínimo.

## Bucle de juego (lado BETA)

```c
FP_Sim s;
FP_SimSetup(&s, semilla, FP_MODE_DM, 10);   /* o el modo que toque */
FP_SimMap(&s, layout);                       /* 0 plaza, 1 dust, 2 oficina, 3 cruce */
FP_BotCfg cfg; FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
/* FP_SimAddBot(&s, pos, &cfg, 100, equipo); */
for (;;) {
    FP_Input in = {0};                       /* teclado/ratón del jugador */
    FP_SimTick(&s, 1.0f / 60.0f, &in);       /* paso fijo: NUNCA dt variable */
    /* leer estado y pintar (ver abajo) */
}
```

Reglas:
- Paso fijo de 1/60 s. El determinismo ×2 del oráculo lo exige.
- El núcleo no dibuja, no carga ficheros y no reserva memoria: todo el
  render y los recursos viven en la capa visual.

Inventario de modelos, mapeo de nodos/anims y licencias: ver `ASSETS.md`.

## Qué pintar (estado de `FP_Sim`)

| Elemento | Campo | Asset sugerido |
|---|---|---|
| Jugador | `playerPos`, `playerYaw`, `playerAlive` (cámara 1ª persona) | — |
| Bot i | `bots[i].pos`, `bots[i].yaw`, `bots[i].alive`, `bots[i].state` | `assets/bot_soldado.glb` |
| Arma del jugador | `playerGunCd` (animación de disparo) | `assets/arma_ak47.glb` |
| Sólidos del mapa | `map` (grid de celdas; `FP_MapSolid(cx,cy)`) | `assets/props_barriles_cajas.glb` en cajas/decoración |
| Bomba (DEMO) | `bombPos`, `bombPlanted`, `bombTimer`, `plantProg`, `defuseProg` | — |
| Muerte (deathcam) | `FP_SimDeathCam(&s, &pos, &yaw, &killer)` | — |
| Marcador final | `FP_SimSummaryGet(&s, &sum)` | — |

## Eventos (kill feed / sonido)

```c
FP_Event ev[FP_EVENTS_MAX];
int n = FP_SimEvents(&s, ev, FP_EVENTS_MAX);   /* últimos hasta 32 */
```

Tipos (`FP_EventType`): `FP_EV_KILL` (actor→víctima; 0 = jugador,
1..n = bot), `FP_EV_PLANT`, `FP_EV_DEFUSE`, `FP_EV_ROUND_END`,
`FP_EV_MATCH_END`. Mapeo sugerido con los WAV de `make sonidos`:

| Evento | WAV |
|---|---|
| disparo del jugador/bot (cono/anim) | `disparo_rifle.wav`, `disparo_escopeta.wav` |
| `FP_EV_KILL` | `muerte.wav`, `impacto.wav` |
| `FP_EV_PLANT` | `plantar.wav` |
| bomba a <5 s (`bombTimer`) | `bomba_tick.wav` |
| `FP_EV_ROUND_END` (explosión) | `explosion.wav` |
| respawn (jugador vuelve a `playerAlive`) | `respawn.wav` |
| pasos (jugador o bots corriendo; `stepTick` cambia) | `paso.wav` |

## Entrada

`FP_Input`: `moveFwd`/`moveSide` (-1..1), `turn` (rad/s), `fire`,
`walk` (caminar lento y silencioso: no emite pasos que la IA oiga).

## Determinismo

- Mismo seed + mismos inputs ⇒ mismo hash (`FP_SimHash`). No introducir
  tiempo real, aleatoriedad externa ni floating no determinista en el
  bucle: todo eso debe quedar en la capa visual.
- Los tests (`make test`) y las demos (`make demo`) deben seguir en
  verde tras integrar: 0 warnings con `-Wall -Wextra -Werror`.

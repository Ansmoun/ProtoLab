# Assets del FPS — qué hay, qué se puede descargar y cómo

## En el repo (comprometidos)

| Asset | Uso |
|---|---|
| `soldado_tactico.glb` | Soldado del bot (referencia del worldmodel r1) |
| `aligerar_soldado.sh` | Reduce el GLB del soldado (por si se re-descarga) |

Generados en local por `make` (no commit):
`ak103.glb` (viewmodel), WAVs de sonido, etc.

## Descargables de Sketchfab (vía `assets/descargar.sh`)

| UID | Asset | Uso previsto |
|---|---|---|
| `21b2e86d257246639ce187b904d124c8` | AK-103 | viewmodel del jugador (ya integrado, B-F5) |
| `armas_r2detta` (pack 26 armas) | rifles/escopetas/pistolas | worldmodels de bots y picks (ronda futura) |
| `brazos_psx` | brazos estilo PSX | viewmodel alternativo low-cost |
| `props_barriles_cajas` | barriles y cajas | props del mapa (cover con textura) |

Los UIDs exactos del pack y props se añaden aquí cuando se integren.

## Token Sketchfab — REGLA DEL CUARTEL

- El token NO vive en este repo. Vive en el cuartel:
  `Ansmoun/Central-` → `ordenes/universales/TOKEN-SKETCHFAB.md`
- Regla: el token se usa SOLO en memoria y JAMÁS se imprime, ni en
  logs, ni en commits, ni en informes.
- `descargar.sh` lo lee del cuartel, lo usa en la petición y lo descarta.
  Patrón: leer fichero → regex `[0-9a-f]{32}` → header `Authorization: Token …`.
- Si el cuartel no está clonado, el script falla con un mensaje claro;
  no hay fallback ni token embebido en ProtoLab (por diseño).

## Uso

```sh
sh assets/descargar.sh            # usa $HOME/github__Ansmoun__Central- por defecto
sh assets/descargar.sh /ruta/al/cuartel
```

El script es idempotente: si el `.glb` ya existe, no re-descarga.

## Paquete Red Eclipse (`assets/re/`, ronda 8) — 7 actores + 7 armas + granada

Origen: GitHub `redeclipse/actors` y `redeclipse/weapons` (submódulos de
media del juego Red Eclipse, github.com/redeclipse/base). Licencia
CC-BY-SA 4.0+ (copia en `re/LICENSE-CC-BY-SA.txt`; el rifle de Viktor Hahn
/Q009 es CC-BY-SA 3.0, ver `re/weapons/rifle` upstream). Aligerado para el
repo (12 MB total):
- Solo `.iqm` (malla) + `.iqm` de animación + diffuse PNG; se descartaron
  DDS, máscaras, normal maps, LODs, ammo/proj/hwep/vwep/item.
- PNG reescalados a máx 512 px (original arriba en upstream).

| Actor | Malla | Animaciones cargadas |
|---|---|---|
| soldado (player) | `actors/player/RE_Player_male.iqm` | idle, runcycle0, gun_fire, dead |
| bailarín (dancer) | `actors/dancer/dancer.iqm` | walk, sprint, jump |
| conserje (janitor) | `actors/janitor/janitor.iqm` | idle, arm-shoot |
| roller | `actors/roller/roller.iqm` | roller-idle, roller-forward, roller-explode |
| sentría | `actors/sentry/drone.iqm` | idle, forward, death |
| dron | `actors/drone/drone.iqm` | — (flota) |
| torreta | `actors/turret/turret_sphere.iqm` | — (gira hacia el jugador) |

| Arma (FPS_W_*) | Modelo IQM | Animaciones |
|---|---|---|
| PISTOLA | corroder | idle, shoot1, reload |
| RIFLE | rifle | idle, shoot, reload |
| SMG | smg | smg_fire, smg_reload |
| SNIPER | plasma | idle, primary, reload |
| ESCOPETA | zapper | reload |
| LMG | minigun | idle |
| CUCHILLO | claw | — |

Granada en vuelo: `weapons/grenade/grenade.iqm`.

Formato: IQM v2 de Red Eclipse (su `src/engine/iqm.h`), que raylib 5+/6
carga de serie (malla: `LoadModel`; anims: archivos con num_joints=0 y
num_poses=N — raylib usa boneCount=num_poses, verificado en `rmodels.c`).
Loader fino del demo: `stubs/fps_iqm.h` (horneado CPU-side + DrawMesh,
patrón RLSW del AK). Orientación: convención Cube Engine (+X), extra yaw
-90° ya aplicado en `demo_fps.c`.

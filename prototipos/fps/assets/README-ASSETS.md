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

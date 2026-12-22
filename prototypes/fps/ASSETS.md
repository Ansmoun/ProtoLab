# ASSETS — inventario y mapeo para la capa visual (carril BETA)

Inventario verificado de `assets/` (todos GLB válidos, glTF 2.0 binario;
créditos y licencias en `CREDITS.md` raíz). Estética objetivo: CS 1.6 /
low-poly PSX, sin PBR.

| Archivo | Contenido | Uso sugerido |
|---|---|---|
| `weapon_ak47.glb` | AK47 low-poly (353 caras) | viewmodel del arma del jugador |
| `bot_soldier.glb` | soldado low-poly (3098 caras) | bots (todos los equipos; tintar por equipo) |
| `props_barriles_cajas.glb` | barriles y cajas PSX | decoración sobre celdas libres del mapa |
| `weapons_r2detta.glb` | pack de 26 armas (125 meshes, nodos por arma) | arsenal de Arms Race y armas de bot |
| `soldier_tactical.glb` | soldado riggeado con 10 anims de combate | skin alternativo del bot (con animación si entra ganim) |
| `brazos_psx.glb` | brazos en 1ª persona riggeados, 18 anims | viewmodel de brazos (draw/fire/idle) |

Sonidos: 9 WAV deterministas generados por código (`make sonidos`;
no versionados: regla `*.wav` del `.gitignore`).

## Mapeo ARMS (escalera de 5) → nodos de `weapons_r2detta.glb`

La escalera del núcleo (`FP_SimSetup`, modo ARMS) es
rifle → smg → escopeta → ligera → cañón final. Nodos equivalentes en el
pack (nombre exacto del nodo raíz de cada arma):

| Tier | Rol | Nodo |
|---|---|---|
| 0 | rifle (rifle por defecto) | `AK47` |
| 1 | SMG | `Mp5K` |
| 2 | escopeta | `SawedOff` |
| 3 | ligera (pistola/DMR ligero) | `Deagle` |
| 4 | cañón final | `L115_Awp` |

Otros nodos de arma disponibles (por si se recalibra la escalera):
`M16A4`, `G36`, `ScarH`, `XM8`, `Famas`, `FN2000`, `P90`, `Uzi`,
`Kriss_Vector`, `VSS_Sniper`, `Barett`, `M60`, `M249`, `Minigun`,
`AA12`, `Glock17`, `Usp45_Silenced`, `M1911`, `LugerP08`, `Revolver`,
`Sten`, `PPHS`, `M1Garand`. Cada arma tiene sub-nodos
(`*_Magazine`, etc.) para animación de recarga.

## Mapeo FSM del bot → anims de `soldier_tactical.glb`

| Estado del núcleo | Animación |
|---|---|
| PATRULLA | (locomoción; sin anim de caminar en el pack: usar idle/pose) |
| BUSCAR | `walking_firing` (o locomoción propia) |
| COMBATE | `standing_firing` / `crouch_firing` / `prone_firing` |
| REPOS (cover) | `crouch_firing` |
| muerte | `dying` / `death_from_front_headshot` / `crouch_death` / `prone_death` |
| granada (futuro) | `throwing_nade` |
| salto (futuro) | `jump_up` |

## Mapeo viewmodel → anims de `brazos_psx.glb`

| Momento | Animación |
|---|---|
| aparición del arma | `ArmsRig|guard_draw` |
| idle | `ArmsRig|guard_idle` |
| disparo | anim de fire del arma montada (o `ArmsRig|finger_gun_fire` como fallback) |
| cuerpo a cuerpo (futuro) | `ArmsRig|knife_draw` / `ArmsRig|knife_hit_01` |

## Pendientes del catálogo (para BETA)

- PSX Industrial Props Vol. 1 (32 props CC0) y PS1/PSX Industrial Pack #1
  (CC0) viven en itch.io: la descarga requiere navegador (no automatizable
  en este sandbox). URLs en `CATALOGO-ASSETS-FPS.md` del cuartel.
- Los mapas TDM de Logicgo Infotech son de pago: descartados (igual que
  el COORD).

## Verificación

- Los 3 GLB nuevos se validaron por cabecera (magic `glTF`, versión 2)
  y lectura del chunk JSON: nodos/meshes/anims listados arriba.
- Integración visual en `INTEGRACION.md` (bucle, eventos, sonido).

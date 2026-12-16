# CREDITS — bases open-source adoptadas (regla de adopción del admin, 2026-12-15)

Toda base ajena se vendored dentro del módulo que la usa, con su licencia al
lado, y se adapta con una capa fina a la API del módulo. Este archivo es el
índice de atribución obligatorio.

| Base | Versión | Licencia | Módulo | Ubicación vendored |
|---|---|---|---|---|
| tomlc99 | master | MIT | gconf | `modulos/gconf/src/vendor/` |
| Nuklear | master | MIT/zlib | gui | `modulos/gui/nk/` |
| flecs | v3.2.11 | MIT | gworld (P-01) | `modulos/gworld/vendor/` |
| miniz | master | MIT (RAD/Valve + contributors) | gassets (P-02) | `modulos/gassets/vendor/` |
| cgltf | master | MIT | gassets (P-02) | `modulos/gassets/vendor/` |
| LuaJIT | 2.1 (master) | MIT | gscript (P-04) | `modulos/gscript/vendor/luajit/` |
| enkiTS | master | zlib | gjob (P-05) | `modulos/gjob/vendor/` |

## Assets Sketchfab (prototipos/fps — carril OMEGA, 2026-12-16)

Modelos GLB descargados de Sketchfab para la demo FPS (viewmodel de arma,
bot, props). Geometría del mapa: por código (sin assets). Todos CC
Attribution — atribución obligatoria al usarlos.

| Asset | Archivo | uid | Autor | URL | Licencia | Fecha |
|---|---|---|---|---|---|---|
| AK47 Low Poly (viewmodel arma) | `prototipos/fps/assets/arma_ak47.glb` | 60d4f359a4ba48509d289ad4a7667854 | reviksedy | https://sketchfab.com/3d-models/ak47-low-poly-60d4f359a4ba48509d289ad4a7667854 | CC Attribution | 2026-12-16 |
| Low Poly Soldier (bot) | `prototipos/fps/assets/bot_soldado.glb` | daf5de38902e458aa57ff5ba9460ca02 | KolosStudios | https://sketchfab.com/3d-models/low-poly-soldier-daf5de38902e458aa57ff5ba9460ca02 | CC Attribution | 2026-12-16 |
| PSX Barrels & Boxes (props mapa) | `prototipos/fps/assets/props_barriles_cajas.glb` | 14e443bf905c460cbe03b01622561b78 | Tomitos_ | https://sketchfab.com/3d-models/psx-barrels-boxes-14e443bf905c460cbe03b01622561b78 | CC Attribution | 2026-12-16 |
| Low-Poly Weapon Asset Pack — 26 armas (arsenal ARMS/ skins de arma) | `prototipos/fps/assets/armas_r2detta.glb` | 762c43cc1532421eb0452b64e2bdd483 | r2detta | https://sketchfab.com/3d-models/low-poly-weapon-asset-pack-762c43cc1532421eb0452b64e2bdd483 | CC Attribution | 2026-12-16 |
| Tactical Soldier game-ready (bot con 10 anims de combate) | `prototipos/fps/assets/soldado_tactico.glb` | 2bfce585144d4403a3ddf76a0e65767a | MissingTray1151 | https://sketchfab.com/3d-models/tactical-soldier-game-ready-low-poly-2bfce585144d4403a3ddf76a0e65767a | CC Attribution | 2026-12-16 |
| PSX First Person Arms (viewmodel brazos, CC0) | `prototipos/fps/assets/brazos_psx.glb` | efd731f559a14ab48e29c8a200d71788 | Drillimpact | https://sketchfab.com/3d-models/psx-first-person-arms-efd731f559a14ab48e29c8a200d71788 | CC0 (atribución agradecida) | 2026-12-16 |

Pendientes de adoptar (visto bueno del admin ya dado a las propuestas):
ENet (gnet, P-12), Tracy/Remotery (telemetry, P-13), FastNoise (procedural,
P-14), ozz-animation (ganim, P-15), Box2D/Jolt/Bullet (gphys, P-09).

Notas:
- Cada módulo mantiene el README de evaluación con el veredicto y las demos
  que validan la base adoptada.
- El stub `modulos/gassets/vendor/miniz_export.h` es nuestro (build estático).
- LuaJIT: el vendor queda SOLO fuente; la librería se compila a `build/`.

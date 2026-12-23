# CREDITS — bases open-source adoptadas (regla de adopción del admin, 2026-12-15)

Toda base ajena se vendored dentro del módulo que la usa, con su licencia al
lado, y se adapta con una capa fina a la API del módulo. Este archivo es el
índice de atribución obligatorio.

| Base | Versión | Licencia | Módulo | Ubicación vendored |
|---|---|---|---|---|
| tomlc99 | master | MIT | gconf | `modules/gconf/src/vendor/` |
| Nuklear | master | MIT/zlib | gui | `modules/gui/nk/` |
| flecs | v3.2.11 | MIT | gworld (P-01) | `modules/gworld/vendor/` |
| miniz | master | MIT (RAD/Valve + contributors) | gassets (P-02) | `modules/gassets/vendor/` |
| cgltf | master | MIT | gassets (P-02) | `modules/gassets/vendor/` |
| LuaJIT | 2.1 (master) | MIT | gscript (P-04) | `modules/gscript/vendor/luajit/` |
| enkiTS | master | zlib | gjob (P-05) | `modules/gjob/vendor/` |
| Box2D | v3.1.0 | MIT | gphys (P-09, carril F1) | `modules/gphys/vendor/box2d/` |
| Jolt Physics (vía joltc) | 5.7.0 | MIT | gphys 3D (P-09) | `modules/gphys/vendor/joltc/` |
| ufbx | latest | MIT | gmesh (FBX loader) | `modules/gmesh/vendor/ufbx/` |
| tinyobjloader-c | master | MIT | gmesh (OBJ loader) | `modules/gmesh/vendor/tinyobjloader-c/` |
| AssetKit | 0.7.4 | Apache-2.0 | gassets (multi-format) | `modules/gassets/vendor/assetkit/` |
| ozz-animation | master | MIT | ganim (skeletal anim C++) | `modules/ganim/vendor/ozz/` |
| Cal3D | 0.13.0 | LGPL-2.1 | ganim (skeletal anim C++) | `modules/ganim/vendor/cal3d/` |

Pendientes de adoptar (visto bueno del admin ya dado a las propuestas):
ENet (gnet, P-12), Tracy/Remotery (telemetry, P-13), FastNoise (procedural,
P-14).
Box2D ya adoptada (3.1.0, fila de arriba). Jolt adoptada vía wrapper C
joltc (amerkoleci/joltc).

Notas:
- Cada módulo mantiene el README de evaluación con el veredicto y las demos
  que validan la base adoptada.
- El stub `modules/gassets/vendor/miniz_export.h` es nuestro (build estático).
- LuaJIT: el vendor queda SOLO fuente; la librería se compila a `build/`.

## Assets 3D (descargados, no vendored)

| Asset | Autor | Licencia | uid | Ubicación | Fecha |
|---|---|---|---|---|---|
| [AK-103 Game-ready Assault Rifle](https://sketchfab.com/3d-models/ak-103-game-ready-assault-rifle-21b2e86d257246639ce187b904d124c8) | bogdanzloy20280 | CC Attribution | `21b2e86d257246639ce187b904d124c8` | `prototypes/fps/assets/ak103.glb` (no versionado; descargar con `assets/download.sh`) | 2026-12-16 |
| [Tactical Soldier game-ready](https://sketchfab.com/3d-models/tactical-soldier-game-ready-low-poly-2bfce585144d4403a3ddf76a0e65767a) (bot con 10 anims de combate) | MissingTray1151 | CC Attribution | `2bfce585144d4403a3ddf76a0e65767a` | `prototypes/fps/assets/soldier_tactical.glb` (versionado ALIGERADO 4.5 MB: textures 512 JPEG, sin TEXCOORD_1, geometría+skin+anims intactos; regenerable con `assets/optimize_soldier.sh`) | 2026-12-16 |
| Red Eclipse (actores + armas IQM) | Red Eclipse Team | CC-BY-SA 4.0+ (piezas aisladas CC-BY-SA 3.0) | — (submódulos `redeclipse/actors`, `redeclipse/weapons`) | `prototypes/fps/assets/re/` (versionado aligerado: sin DDS/normal/mask, PNG≤512) | 2026-12-17 |

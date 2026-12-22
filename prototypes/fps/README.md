# ProtoLab FPS — prototipo BETA (prototypes/fps/)

Demo FPS estilo **Combat Master con estética CS 1.6** (low-poly, colores planos,
sin postproceso) sobre SOLO el motor (fachada gmotor + módulos). Es el
**ÁRBITRO** del motor: cada hueco que la demo necesite se pide a ALFA/BRAVO
por el buzón y se cubre con un STUB local en `stubs/`.

## Estado

| Unidad | Qué | Estado |
|---|---|---|
| B-F1 | Jugador FPS: cámara 1ª persona, caminar/correr/agachar/saltar, colisión contra el mapa | **hecha** |
| B-F2 | Armas hitscan (pistola, rifle, SMG, sniper, cuchillo) | **hecha** |
| B-F3 | ADS | **hecha** |
| B-F4 | HUD estilo CS | **hecha** |
| B-F5 | Viewmodel AK-103 (asset Sketchfab) | **hecha** |
| B-F6 | Granadas (arco, rebote, daño por área) | **hecha** |
| B-F7 | Escopeta y LMG (perdigones, patrones de retroceso por arma) | **hecha** |
| B-F8 | Lean/bordeo (Q/E, disparar desde cover) | **hecha** |
| B-F9 | Pulido de cámara (head-bob, FOV al correr, screen-shake) | **hecha** |
| B-F10 | Sonidos procedurales (disparo, recarga, explosión) | **hecha** |
| B-F11 | Bots enemigos (patrulla, persecución, disparo) — STUB | **hecha** |
| B-F12 | Hitmarker + indicador de dirección de daño | **hecha** |
| B-F12+ | HUD auditado y espejado corregido (hueco RLSW-2D) | **hecha** |
| B-F13 | Patrones de retroceso estilo CS (rifle 12 pasos) | **hecha** |
| B-F14 | Mira telescópica del sniper | **hecha** |
| B-F15 | Kill feed | **hecha** |
| B-F16 | Radar estilo CS 1.6 | **hecha** |
| B-F17 | Precisión al agacharse (spread ×0.6) | **hecha** |
| B-F18 | Pisadas procedurales ligadas al head-bob | **hecha** |
| B-F19 | Tick de confirmación de impacto | **hecha** |
| B-F20 | Bots reaccionan al daño (alerta 5 s sin LOS) | **hecha** |
| B-F21 | La explosión de granada alerta a los bots en 10 m | **hecha** |
| B-F22 | Ronda: cronómetro y banners de estado | **hecha** |

### B-F23 … B-F98 (polish y cierre de la fase 1)

Todo **hecha** y con oráculo VERDE (detalle por unidad en `STATUS.md`):
documentación (B-F23), kick de viewmodel y sonido de cambio (B-F24/25),
blips de radar alertados y de granadas (B-F26/45/74), viñeta de daño y
vida baja ligada al latido (B-F28/60/84), rebotes y sonidos de granada
(B-F29/52/69), salto/aterrizaje (B-F32), arma vacía y recargas
(B-F33/34/47/48/83), cuchillo (B-F35/36), destello y smoke de explosión,
quemadura y estela (B-F37/40/80/93), casquillos con clink (B-F38/67/68),
peso del arma, freno de ADS y sigilo (B-F42/43/58/91), pisadas de bots
(B-F44/46), progreso de recarga (B-F47), cooldown de granada (B-F49),
respiración del arma (B-F50/76), pausa (B-F51/53), respawn de blancos
(B-F54), agujeros de bala (B-F55), reinicio de ronda (B-F56/63),
marcador TAB (B-F57), charco y golpe sordo (B-F59/77), smoke de cañón
(B-F61), munición parpadeante (B-F62), crosshair rojo y bloom
(B-F64/78), punch de cámara (B-F65), barrido por arma (B-F66), feed con
arma (B-F15/89), ayuda de controles (B-F70/98), sway lateral (B-F71),
jingles de ronda (B-F72), mecha en HUD y granada (B-F73/85), ping de
radar (B-F74), estrés ASan (B-F75), auto-cambio arma seca (B-F79),
determinismo (B-F81), marcador W/L (B-F82), sombras de contacto
(B-F86), contador de enemigos (B-F87), pose de carrera y sacar arma
(B-F88/94), precisión de ronda (B-F90), salpicadura de sangre (B-F92),
cono de radar (B-F95), racha de bajas (B-F96) y silencio con M (B-F97).

### B-F100 … B-F106 (feedback de combate)

Todo **hecha**: trazadoras del jugador y de los bots (B-F100/102),
chispas de impacto en pared (B-F103), polvo del impacto (B-F104), onda
expansiva de la granada (B-F105) y el feed etiqueta "(GRANADA)" las
bajas por explosión (B-F106).

## Uso

```sh
make            # build/demo: build/fps_demo
make test       # oráculo headless determinista
make asan       # oráculo bajo ASan/UBSan
FPS_SHOT=/tmp/fps.png:120 ./build/fps_demo   # captura determinista a los 2 s
```

Controles: WASD mover, SHIFT correr (pose de carrera, B-F88), CTRL/C
agachar (mejora el spread, B-F17), ESPACIO saltar y reiniciar la ronda
cerrada (B-F56), ratón mirar, ESC salir. 1-5 armas, 6 escopeta, 7 LMG
(B-F79: arma seca del todo cambia sola a la pistola). Botón derecho: ADS
— cancela el sprint (B-F91); el sniper saca mira telescópica (B-F14).
G lanza granada (B-F6). Q/E bordean (lean, B-F8). ALT caminar sigiloso
(B-F58). TAB marcador (B-F57). P pausa (B-F51). M silencio (B-F97).

Envs de captura determinista: `FPS_SHOT=ruta:frames` (captura UN frame;
la ejecución corta en ese frame sin correr su update), `FPS_ARMA=e|l|s|c`
(cambia el arma en el fotograma 5), `FPS_MOVE=1` (avanza), `FPS_LEAN=d|i`,
`FPS_ADS=1` (apunta), `FPS_RONDA` (pre-mata los targets: banner de ronda),
`FPS_WIN=ANCHOxALTO`.

## Modo procedural 3D (garena + raylib)

`build/fps_procedural_demo` es el modo de integración 3D sin textures, GLB ni
IQM. Usa `garena` para la arena de 72×72 m, maniquíes de 11 partes, armas
multiparte y animaciones; `gmath` para transforms; `gvfx` para impactos;
`gprofile` para update/draw; y `rla_synth` para el disparo sintetizado en live.
El render genera mallas con `GenMeshCube`, `GenMeshSphere` y
`GenMeshCylinder`, o usa primitivas nativas con `FPS_PRIMITIVES=1`.

```sh
make procedural                 # compila el demo procedural
make procedural-test            # puente headless: mapa, entidades y animación
make procedural-shot            # primera persona + orbital + doble render + oráculo
make procedural-asan            # ASan/UBSan del puente
FPS_ORBIT=1 ./build/fps_procedural_demo
FPS_PRIMITIVES=1 ./build/fps_procedural_demo
```

Controles: WASD, ratón, clic izquierdo para fuego, derecho para ADS, R para
recargar, ESPACIO para saltar y ESC para salir. `FPS_SHOT=ruta:frames` produce
captura determinista; `FPS_ORBIT=1` cambia a una cámara orbital de inspección.
El demo clásico `build/fps_demo` y sus assets se conservan; el loader IQM se
actualizó a `UnloadModelAnimations` para raylib 6.2. Capturas de evidencia:
`demo/capture_procedural.png` y `demo/capture_procedural_orbit.png`.

## Arquitectura

- `src/fps_core.c/.h` — núcleo headless determinista (jugador, movimiento,
  colisión vía stub). Sin raylib, sin malloc, dt fijo 1/60 inyectado.
- `stubs/` — `fps_collide3d_stub` (**STUB: espera gphys-3D**, colisión AABB 3D
  + raycast 3D pedidas por buzón) y `fps_bots_stub` (**STUB: espera ai 3D**,
  bot mínimo: patrulla + persecución + disparo, pedido B-F11). Se sustituyen
  cuando los módulos lleguen.
- `demo_fps.c` — capa raylib: dibuja el mapa, aplica la pose interpolada por
  alpha al Camera3D, bombea ginput y manda el loop reemplazable de gmotor
  (WindowShouldClose + GM_Tick/GM_Draw a mano, demo de G2).
- `tests/` — oráculo: 84 checks deterministas + golden espejo.

## Huecos del motor detectados (pedidos enviados por buzón)

1. **gphys-3D**: colisión AABB 3D + raycast 3D (B-F1, B-F2) — stub local activo.
2. **camera**: ajuste de target dinámico por toma 3D (free-look FPS); hoy
   `RLC_AddShot3D` fija el target para siempre y `RLC_MoveShot` solo mueve la
   posición. La demo copia la pose del núcleo al Camera3D directamente
   (mismo patrón que RLC_Apply3D).
3. **RLSW-2D**: los primitivos 2D se rasterizan con Y invertida
   (screen = wh − y_draw; los triángulos exigen además shoelace negativo en
   coords de dibujo) y el PNG de captura guarda R/B intercambiados. La demo
   lo workaroundea con `hud_text()`/`hud_rect()` y el orden del wedge
   (medido y documentado en STATUS.md, B-F12/B-F12+).

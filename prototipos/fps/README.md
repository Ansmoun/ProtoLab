# ProtoLab FPS — prototipo BETA (prototipos/fps/)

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

## Uso

```sh
make            # build/demo: build/fps_demo
make test       # oráculo headless determinista
make asan       # oráculo bajo ASan/UBSan
FPS_SHOT=/tmp/fps.png:120 ./build/fps_demo   # captura determinista a los 2 s
```

Controles: WASD mover, SHIFT correr, CTRL/C agachar (mejora el spread,
B-F17), ESPACIO saltar, ratón mirar, ESC salir. 1-5 armas, 6 escopeta, 7
LMG. Botón derecho: ADS (el sniper saca mira telescópica con sensibilidad
reducida, B-F14). G lanza granada (B-F6; la explosión alerta a los bots,
B-F21). Q/E bordean (lean, B-F8).

Envs de captura determinista: `FPS_SHOT=ruta:frames`, `FPS_ARMA=esc|lmg|sniper`
(cambia el arma en el fotograma 5), `FPS_MOVE=1` (avanza), `FPS_LEAN=d|i`,
`FPS_ADS=1` (apunta), `FPS_RONDA` (pre-mata los targets: banner de ronda).

## Arquitectura

- `src/fps_core.c/.h` — núcleo headless determinista (jugador, movimiento,
  colisión vía stub). Sin raylib, sin malloc, dt fijo 1/60 inyectado.
- `stubs/` — `fps_collide3d_stub` (**STUB: espera gphys-3D**, colisión AABB 3D
  + raycast 3D pedidas por buzón) y `fps_bots_stub` (**STUB: espera ia 3D**,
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
   (medido y documentado en ESTADO.md, B-F12/B-F12+).

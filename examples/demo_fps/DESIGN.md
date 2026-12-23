# DESIGN.md — demo_fps: Demo Integrador FPS

Demo integrador que usa el máximo de módulos relevantes de ProtoLab para
construir un FPS jugable. Estética táctica (CS) con mecánicas modernas
(Combat Master).

## 1. Módulos a usar

| Módulo | Uso concreto |
|--------|--------------|
| ginput | Input: WASD, mouse look, space, ctrl, shift, click |
| gmath | Matemáticas: vectores, quaternions, matrices |
| gmem | Allocadores arena/pool para entidades |
| gtime | Reloj maestro, delta time, timers |
| gphys | Física: colisión player-vs-nivel (cajas) |
| gworld | ECS: entidades (player, targets, cajas) |
| repr3d | Render 3D: cámara, meshes, luces |
| gdraw | Draw calls: primitives, text |
| gsprite | HUD: sprites 2D superpuestos |
| gui | UI: panels, text (opcional para FASE 1) |
| gassets | Carga de recursos (FASE 2: GLB) |
| gmesh | Meshes: carga GLB (FASE 2) |
| ganim | Animación esquelética (FASE 2/3, opcional) |
| audio | Sonidos: disparo, recarga (FASE 2/3) |
| particles | Partículas: impacto de balas (FASE 3) |

### Exclusiones explícitas

| Módulo | Razón de exclusión |
|--------|-------------------|
| gnet | Sin multiplayer en esta fase (single player) |
| gscript | Sin scripting en esta fase (C puro) |
| gnav | Sin IA de bots en FASE 1 (targets estáticos) |
| geditor | No es editor |
| gstream | No hay streaming de assets en esta fase |
| gsave | No hay guardado/carga de estado |
| gconf | Configuración no necesaria para demo |
| gconsole | Consola no necesaria |
| gpack | Empaquetado no aplicado |
| gtile / gtiles | Nivel no es tile-based |
| gscene | Escenas no gestionadas en esta fase |
| gsprite | HUD se hace con gdraw directo (FASE 1) |
| gbatch | Batching no necesario para demo pequeña |
| gvfx | VFX advanced no en FASE 1 |
| gprofile | Profiling no necesario |
| gloc | Localización no aplicada |
| gmem | Ya usado, ver tabla arriba |
| gmat | Álgebra lineal (gmath lo cubre) |
| gmotor | Game loop lo implementa el demo |
| gstream | Streaming no aplicado |
| gtest | Framework de testing interno |
| gtiles | Nivel no es tile-based |
| gworld | ECS usado para entidades |

## 2. Bucle de juego

```
Input (ginput)
  → Update Player (movimiento, cámara, colisión)
  → Update Armas (disparo, recarga, recoil)
  → Física (gphys: colisión player-vs-cajas)
  → Render (repr3d + gdraw: nivel, player view, targets)
  → HUD (gdraw: crosshair, HP, ammo, kills)
```

## 3. Estructura de archivos

```
examples/demo_fps/
├── DESIGN.md          ← este archivo
├── Makefile           ← build del demo
├── main.c             ← punto de entrada + bucle principal
└── (futuro) fps_*.c   ← módulos internos si se dividen
```

Preferimos 1 main.c para FASE 1. Si crece, se divide en módulos internos.

## 4. Assets

**FASE 1**: Solo primitivas procedurales (cajas, suelo, paredes, targets).
Sin GLB, sin textures, sin animación.

**FASE 2**: Reemplazar arma procedural por GLB del repo o cubo largo.
Usar gassets + gmesh para cargar.

**FASE 3**: Opcional: targets GLB, partículas de impacto.

## 5. Criterios de éxito por fase

### FASE 1: FPS jugable con primitivas
- WASD mueve el player
- Mouse rota la cámara (yaw + pitch, clamp ±89°)
- Space salta
- Ctrl agacha (cámara -40%, velocidad 50%)
- Shift esprint (+50% velocidad)
- Click izquierdo dispara (hitscan)
- Recoil: pitch +0.5° por disparo, decae en 0.3s
- Ammo 30/30, R recarga (2s)
- Cadencia 600 RPM (0.1s entre disparos)
- 5 cubos rojos estáticos → cambian a gris al recibir hit
- HUD: crosshair, HP 100, Ammo 30/30, Kills 0
- Compila y corre: exit 0 (o 124 si render loop)

### FASE 2: GLB + viewmodel
- Arma GLB en esquina inferior derecha
- Bobbing simple con movimiento
- Animación de disparo procedural (retroceso 5cm)
- Targets: mantener primitivas (decisión documentada)

### FASE 3: Pulido táctico
- ADS: click derecho reduce FOV 30%, reduce recoil 50%
- Slide: shift+ctrl mientras corres
- Killstreaks: notificación visual
- Respawn si y < -10

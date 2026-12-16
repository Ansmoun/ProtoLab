# ESTADO — prototipos/fps (carril BETA)

## 2026-12-16 — B-F3 + B-F4 (ADS y HUD estilo CS)

**B-F3:** ADS con transición 0..1 por arma (pistola 8/s, rifle 7/s, SMG 9/s,
sniper 4/s), FOV objetivo por arma (sniper 18°, rifle 55°, resto 60°),
spread multiplicado (sniper ×0.05 en ADS pleno), viewmodel que centra al
apuntar. Checks 23-25.

**B-F4:** HUD estilo CS 1.6: crosshair dinámico (hueco = spread real del
núcleo ×2600 px/rad), vida+armadura con daño de caída (>12 m/s de impacto,
armadura absorbe 50%), munición/reserva, marcador de kills, nombre de arma y
estado de recarga. Checks 26-28 (daño de caída, caída inocua, kills).

**Oráculo:** 28 checks VERDE + golden byte a byte + ASan/UBSan limpio +
0 warnings. Captura FPS_SHOT con HUD completo verificada por muestreo
(HP/ARMOR 383, AMMO 288, KILLS 91, crosshair 56 muestras).

**Fricción de entorno (errores-vividos candidato):** TakeScreenshot de
raylib+RLSW exporta el framebuffer volteado verticalmente; la verificación
visual por muestreo debe invertir Y (probado con programa aislado).

**Hueco de motor (pedido menor en vuelo):** ginput no tiene fuente "ratón"
(ejes dx/dy); el delta se lee directo en la demo mientras llega.

## 2026-12-16 — B-F2 v0.2.0 (armas hitscan)

**Qué:** 5 armas (pistola semi 34 dmg/5 Hz, rifle auto 36/10 Hz, SMG auto
26/12.5 Hz, sniper 115/0.8 Hz, cuchillo melee 55/2.2 m) con: spread por
movimiento/aire (LCG determinista propio), patrón de retroceso por arma con
recuperación de vista, recarga con reserva, cambio de arma con cooldown de
saque, hitscan con slab test contra mapa y blancos, galería de 4 blancos con
HP. Demo: trazadoras/sparks por ttl, fogonazo, viewmodel low-poly por arma,
script determinista de captura (FPS_SHOT dispara ráfaga a la galería).

**Oráculo:** 22 checks VERDE (B-F1 12 + B-F2 10: cadencia semi/auto,
recarga, hitscan contra cara con normal, daño/muerte, alcance melee,
retroceso+recuperación, spread por movimiento, determinismo del combate
memcmp ×2) + golden byte a byte + ASan/UBSan limpio + 0 warnings.

**Evidencia visual:** FPS_SHOT frame 40 bajo Xvfb+RLSW: blancos rojos
(249 muestras), cajas madera, HUD lime, viewmodel gris (muestreo RGB).

**Correcciones internas:** FpsInput.cambiar_arma explícito (memset-safe);
convención forward = (-sin yaw, -cos yaw) documentada; cooldown de saque
0.35 s cuantizado por float (documentado en el check de cadencia).

**Pendiente del buzón:** gphys-3D (sin ack aún); camera target dinámico.

## 2026-12-16 — B-F1 v0.1.0 (jugador FPS sobre gmotor)

**Qué:** núcleo headless determinista (jugador 1ª persona: caminar 4.6,
correr 7.0, agachar 2.5 m/s, salto 6.4, gravedad 19.6, agachar suavizado de
ojos, step-up ≤0.55 m), colisión AABB 3D por stub local, capa raylib con
estética CS 1.6 (colores planos, sin postfx) corriendo sobre la fachada
gmotor con LOOP REEMPLAZABLE (host manda WindowShouldClose + GM_Tick/GM_Draw:
demo de G2). Mapa por código: suelo 40x40, muros, cajas de cover apiladas,
torre con escalones.

**Oráculo:** tests/test_fps_core.c 12 checks VERDE (velocidades de crucero,
sprint/crouch, salto+aterrizaje, bloqueo en X, step-up, fricción, yaw,
pitch acotado, interp alpha, levantarse bloqueado bajo tapa, determinismo
memcmp ×2 runs) + golden espejo byte a byte (tests/golden/fps_trace.golden,
491 bytes) + ASan/UBSan limpio + 0 warnings.

**Evidencia visual:** captura determinista FPS_SHOT=/tmp/fps_b1.png:120 bajo
Xvfb+RLSW: cielo (110,140,157), suelo arena (150,130,110), bloques grises y
HUD lime verificados por muestreo de píxeles.

**Huecos del motor → pedidos por buzón (broadcast, ack pendiente):**
1. gphys-3D: colisión AABB 3D + raycast 3D → STUB local
   stubs/fps_collide3d_stub.c (marcado `STUB: espera gphys-3D`).
2. camera: target dinámico por toma 3D (free-look); hoy la demo copia la
   pose del núcleo al Camera3D (patrón RLC_Apply3D).

**Siguiente:** B-F2 armas hitscan (pistola, rifle, SMG, sniper, cuchillo)
sobre raycast del stub; ADS (B-F3) y HUD (B-F4) después.

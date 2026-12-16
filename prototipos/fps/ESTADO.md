# ESTADO — prototipos/fps (carril BETA)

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

# REFERENCIAS — camera (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. Fichas del cuartel leídas con citas verificadas.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `camera/alfa-S3-sintesis-camera.md` | síntesis S3 (G4 + B2 + U72) | BASE; bloques 2D y frustum-offset ya absorbidos (rlc2 v0.1 / rlc S3) |
| `camera/alfa-S3` §2 (Godot G4) | suavizado 2D | "suavizado por VELOCIDAD exponencial (no lerp por frame fijo — determinista y portable)" — aplicar al FOLLOW 3D que falta |
| `camera/alfa-S3` §2 (bgfx B2) | view transform | "N cámaras = N views del mismo frame (split-screen y render a textura caen gratis del modelo de views)" — el STACKING pedido por la ficha |
| `camera/alfa-S3` §2 (Godot G4) | proyecciones | "la FRUSTUM con offsets (render-to-texture asimétrico, split-screen)" ya absorbida como offset; falta el FRUSTUM como 6 PLANOS consultables (frustum completo con test exacto, requisito F1) |
| `camera/alfa-S3` §3 | exclusiones | Doppler en cámara = de audio; smoothing multihilo fuera — single hilo con presupuesto |

## ADOPTA (con cita)

1. **Follow 3D con amortiguación exponencial por VELOCIDAD** — S3/G4:
   el suavizado correcto es por velocidad exponencial, "no lerp por frame
   fijo — determinista y portable". Traducción: `RLC_Follow3D(id, tx, ty,
   tz, speed)` con `p += (t−p)·(1−exp(−speed·dt))` por Tick; `speed` es
   el tiempo-característica de Godot (position_smoothing_speed). El shot
   persigue al objetivo; `RLC_Follow3D` con id −1 desactiva.
2. **Frustum completo como 6 PLANOS consultables** — requisito F1 del
   roadmap ("frustum con test unitario exacto") y puerta del culling de
   gbatch (F1: "planos, no AABBs sueltos"). Traducción: `RLC_Frustum(out
   6 planos)` construye los planos del shot 3D ACTIVO (pos/target/fov,
   aspecto 4:3 de época, sin offset) y `RLC_FrustumSphere(x,y,z,r)`
   clasifica esferas: dentro/interseca/fuera con números exactos. Los
   planos alimentan gbatch sin recomputar.
3. **Stacking: N cámaras = N views ordenadas** — S3/B2: el modelo de
   views hace que split-screen y render a textura "caigan gratis".
   Traducción: registro de capas `RLC_StackPush(id, orden, rect Q8)` con
   orden estable (inserción), lectura `RLC_StackAt(i)` y `RLC_StackClear`;
   el backend itera una view por entrada. Datos, no código de juego.

## DESCARTA (y por qué)

1. **Doppler del oyente en el nodo cámara** — S3 §3: "audio lo decide
   audio"; el oyente ya vive en rla.
2. **Smoothing multihilo** — S3 §3: "single-hilo con presupuesto".
3. **Proyección ORTHO/FRUSTUM completa de Godot (oblique near plane)** —
   el offset de frustum S3 ya cubre split-screen asimétrico; la matriz
   oblique completa no tiene caso de uso en el catálogo actual (los
   reflejos por textura llegan con gvfx F3; se re-evalúa ahí).
4. **Animators FPS/Maya de Irrlicht** — U72: van a gphys (colisión
   elipsoidal) y al gameplay; camera solo sostiene shots/paths.

# CAM2D — contrato S3 §2D de la capa de seguimiento 2D (rlc2)

Documento de contrato de la unidad v0.4.0 (ficha alfa-S3, cuartel Central-).
Lee primero `docs/ENGINE.md` (núcleo de tomas rlc) y `src/rlc2.h` (API).

## 1. Qué decide esta capa

El núcleo rlc (v0.1.0) decide QUÉ toma está activa y su shake/handheld.
La capa rlc2 decide CÓMO SIGUE la cámara 2D a un objetivo del mundo:
anchor, límites, suavizado, márgenes de arrastre, zoom por eje y teleport.
C99 puro, cero malloc, cero relojes (dt explícito). Determinista.

## 2. Anchor modes (S3 §2D, Godot G4)

- `RLC2_ANCHOR_DRAG_CENTER` (default): el punto suavizado es el CENTRO de
  la vista; los drag margins aplican alrededor del centro.
- `RLC2_ANCHOR_FIXED_TOPLEFT`: el punto suavizado es el TOP-LEFT de la
  vista; persigue al objetivo directamente, sin márgenes.

## 3. Suavizado por velocidad exponencial (no lerp por frame)

`p += (deseado - p) * (1 - e^(-k*dt))` — exacto para dt VARIABLE
(independiente del framerate; dos pasos de dt/2 = un paso de dt, verificado
en el oráculo). `smooth_k = ln 2` con `dt = 1` da factor exacto 1/2, que
es como el oráculo prueba números redondos. `k <= 0` = seguimiento seco
(un paso). Godot G4 pedía "suavizado por velocidad exponencial, no lerp
por frame fijo": esto ES ese contrato.

## 4. Drag margins con offset acumulado (solo drag-center)

El objetivo dentro del margen NO arrastra la vista; solo el EXCESO
desplaza el deseo del frame: `deseado = p + (rel - clamp(rel, márgenes))`.
El offset se acumula por frame a través de la posición (sin estado extra);
la vista converge hasta que el objetivo queda dentro del margen.
Margen 0 en un lado = sigue directo por ese lado. Márgenes negativos se
corrigen a 0 en Init.

## 5. Límites por lado

El rect visible (vista efectiva / zoom) se mantiene dentro de
`RLC2_Limits`: en drag-center se clampa el CENTRO a
`[lo + vista/2, hi - vista/2]`; en fixed-top-left se clampa el ORIGEN a
`[lo, hi - vista]`. Si la vista no cabe en un eje, se fuerza el centro
del rango. Sin límites válidos (`right <= left` o `bottom <= top`) no hay
clamp. El clamp aplica en Init, Teleport y CADA Update (una vista que el
suavizado saca de límites vuelve a entrar el mismo frame).

## 6. Zoom por eje

`zoom_x`/`zoom_y` independientes; la vista efectiva es
`view / zoom`. Zoom <= 0 se corrige a 1 en Init y se IGNORA en SetZoom
(no cambia el zoom actual). Cambiar el zoom NO re-clampa retroactivo:
el clamp ocurre en el siguiente Update/Teleport.

## 7. Teleport

`RLC2_Teleport(x, y)` ancla el punto al objetivo SIN suavizado y clampa;
resetea cualquier convergencia pendiente. Es el "reset de smoothing al
teletransportar" de la ficha S3.

## 8. Coste y verificación

- Coste medido: **14.7 ns/update** (1M updates, márgenes + límites +
  exponencial activos) — contrato del módulo ≤ 0.01 ms (~680× de margen).
- Oráculo `../../../test/camera/test_cam2d.c` (**26 checks**): defaults, seco, factor
  exacto 1/2, invariante de dt, márgenes simétricos/asimétricos, límites
  por modo, vista más grande que los límites, zoom por eje, zoom inválido,
  teleport, y ESPEJO GOLDEN de 6 frames con target/zoom/teleport
  (`../../../test/camera/golden/camera_cam2d_trace.golden`; regenerar con
  `-DRLC2_GEN_GOLDEN` solo ante cambio de contrato).
- Fantasma `../../../test/camera/ghost_cam2d.c` con `-DRLC2_DISABLED`: API inerte, todo
  en cero, sin crash. `make test` ejecuta los cuatro suites del módulo.

## 9. Qué NO entra (ficha S3 §3)

- Doppler de audio en el nodo cámara (lo decide el módulo audio).
- Smoothing física multihilo: single-hilo con presupuesto.
- Proyecciones 3D con offsets (frustum asimétrico): bloque 3D de S3,
  unidad separada sobre rlc (Get3D), no en esta capa 2D.

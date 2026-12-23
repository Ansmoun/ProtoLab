# DEFECTS.md — Defectos del motor ProtoLab descubiertos por el FPS probe

Fecha: 2026-12-23.
Origen: `examples/demo_fps_probe/` — FPS mínimo como sonda de defectos.
Cada entrada tiene evidencia reproducible. La columna **Decisión** queda
pendiente — la cierra el evaluador.

---

## DEF-001: UV descartada en el bridge gmesh→grender3d

- Módulo: bridge gmesh→grender3d
- Severidad: degradante
- Repro mínimo:
  ```bash
  make -C examples/demo_fps_probe && ./build/demo_fps_probe --once
  # salida: "UV presente en GLB: SÍ → DESCARTADA al adaptar a grender3d"
  ```
- Esperado: el GLB tiene UVs (fmt=0x7 incluye GME_VF_UV); el bridge debería
  preservarlos o proveer un path de texturizado.
- Real: el vertex format fijo de grender3d es pos(3f)+color(3f)=24B. Los UVs
  (8B por vértice) se descargan en la adaptación. Los props se renderizan
  con color derivado de la normal, sin textura.
- Evidencia: log del probe (`UV presente en GLB: SÍ → DESCARTADA`);
  `grender3d.h` define vertex format fijo sin UV; pixel central del FBO
  RGBA(126,141,210,255) = color de normal, no textura.
- Impacto en el FPS: props sin textura — se ven como figuras de color plano
  derivado de normales.
- Decisión: pendiente

## DEF-002: Normales fuera del vertex buffer → sin iluminación real

- Módulo: grender3d
- Severidad: degradante
- Repro mínimo: mismo comando que DEF-001. El shader no tiene código de
  iluminación.
- Esperado: las normales del GLB deberían estar en el vertex buffer y el
  shader debería aplicar iluminación (al menos directional).
- Real: el vertex format es pos+color. El shader vertex hace solo
  `gl_Position = mvp * vec4(pos,1.0)` y pasa color. El fragment shader es
  `frag_color = vec4(v_color,1.0)`. No hay normals ni lighting uniforms.
- Evidencia: `modules/grender3d/grender3d.c` — `GR_VS_SOURCE` y `GR_FS_SOURCE`;
  vertex format en `grender3d.h` (pos+color, sin normal).
- Impacto en el FPS: sin iluminación dinámica. Las superficies se ven planas
  (color precomputado en CPU desde la normal al adaptar el layout).
- Decisión: pendiente

## DEF-003: Sin instancing/batching → N draw calls por frame

- Módulo: grender3d
- Severidad: ~~degradante~~ → **RESUELTO en motor** (2026-12-23)
- Repro mínimo (antes del fix):
  ```bash
  ./build/demo_fps_probe --headless --frames 100 --instances 64
  # el loop dibuja 64+3 = 67 draw calls por frame
  ```
- Esperado: una API de instancing o batching para dibujar N instancias con
  1 draw call.
- Real (antes): `grender3d_draw_mesh()` dibujaba un mesh por llamada. No
  existía una variante instanciada ni batching. N instancias = N llamadas.
- Evidencia (antes): interposer temporal de `glDrawElements` sobre 100
  frames headless: `elements_noninstanced_calls=6700`,
  `elements_instanced_calls=0` (67 llamadas/frame). Exit 0 y pixel central
  RGBA(126,141,210,255).
- Impacto en el FPS (antes): overhead CPU O(N) por frame. Con 64 instancias
  + 3 objetos extra = 67 draw calls/frame.
- **Resolución (esta ronda)**: se eligió **Opción A, hardware instancing**.
  Se añadieron a grender3d (solo adiciones a la API):
  `grender3d_instanced_create`, `grender3d_instanced_destroy` y
  `grender3d_draw_mesh_instanced`. Cada instancia tiene 20 floats (80 bytes):
  mat4 model colonne-major como cuatro vec4 + color RGBA. El pipeline usa
  `SG_VERTEXSTEP_PER_INSTANCE` y `sg_draw(..., count)`; el buffer de
  instancias es transitorio y se actualiza antes del draw. `count` se limita
  a `max_instances` si se excede. El mesh base debe vivir mientras se use
  el mesh instanciado.
- Evidencia (después): el mismo contador sobre 100 frames headless reporta
  `elements_noninstanced_calls=0`, `elements_instanced_calls=100`,
  `elements_instanced_instances=6700`: **1 llamada GL por frame en vez de
  67**. `--once` y `--frames 100` en windowed terminan con exit 0; pixel
  headless sigue RGBA(126,141,210,255). Una prueba focalizada con dos instancias en
  posiciones/colores distintos también pasó, y solicitar 3 con capacidad 2
  produjo exactamente 2 instancias (clamp).
- Rendimiento medido en llvmpipe (sin interposer): 5 runs de 100 frames,
  baseline 0.308 s vs instanciado 0.295 s de media; 3 runs de 1000 frames,
  baseline 1.491 s vs instanciado 1.523 s. **No hay mejora sustancial
  demostrable en software rendering**: el rasterizador llvmpipe y la
  subida transitoria del buffer dominan el coste; la reducción de draw
  calls sí está verificada. No se afirma una mejora en GPU real sin medirla.
- Decisión: **arreglado en motor** (hardware instancing implementado y
  verificado; límite de rendimiento documentado)

## DEF-004: Mouse-look sin pointer grab+warp → se detiene en el borde

- Módulo: ginput_x11
- Severidad: ~~degradante~~ → **RESUELTO en motor** (2026-12-23)
- Repro mínimo (antes del fix): modo windowed, inyectar MotionNotify
  repetidamente hacia el borde de la ventana con XTEST. Los deltas
  decaían a 0 porque el cursor se.atascaba en el borde.
- Esperado: pointer grab + warp para mouse-look infinito (estándar FPS).
- Real (antes): `ginput_x11.c` no contenía `XGrabPointer` ni
  `XWarpPointer`. Los deltas solo se generaban por `MotionNotify` dentro
  de la ventana; al llegar el cursor al borde, no había más movimiento
  relativo detectable.
- Evidencia (antes): test con XTestFakeMotionEvent hacia el borde (x=790
  en ventana de 800px), 5 iteraciones, **sin warp**: deltas =
  (0,0),(0,0),(0,0),(0,0),(0,0) — cursor atascado. Pixel sin cambio.
- Impacto en el FPS (antes): mouse-look se detenía en el borde de la
  ventana. No había mouse-look infinito.
- **Resolución (esta ronda)**: se añadieron a ginput_x11 (solo adiciones,
  API existente intacta):
  - `ginput_x11_grab_pointer()` — XGrabPointer (PointerMotionMask|
    ButtonPress/ReleaseMask, owner_events=True). Requiere ventana mapeada
    y con foco (llamar tras XMapWindow+XFlush+XSync).
  - `ginput_x11_ungrab_pointer()` — XUngrabPointer.
  - `ginput_x11_poll_warp()` — poll + XWarpPointer al centro de la
    ventana cada frame. El MotionNotify sintetizado por el warp se ignora
    (has_last_pos=0 → solo fija posición base, no acumula delta).
  El demo_fps_probe ahora hace grab al inicio, poll_warp en cada frame,
  ungrab al salir.
- Evidencia (después): test con XTEST hacia el borde (x=790), 5
  iteraciones, **con warp**: deltas = (0,0) warmup, luego **(390,0)
  consistentemente** en iter 1-4 — el warp re-centra el cursor y cada
  inyección genera delta completo. Readback de pixel (GL raw antes del
  swap): BEFORE yaw=0 → RGBA(255,0,0,255) (cubo rojo visible);
  AFTER yaw=-4.68 → RGBA(38,43,51,255) (clear color — el cubo rotó fuera
  del centro). **Cámara rotó visualmente.** Exit 0.
- Verificación Xvfb :99: XGrabPointer→GrabSuccess(0), XWarpPointer
  mueve cursor (confirmado con XQueryPointer), XTEST
  (XTestFakeMotionEvent) funciona. libXtst6+libXext6 añadidos a
  /workspace/eglroot para el cliente XTEST.
- Decisión: **arreglado en motor** (grab+warp implementados y verificados
  end-to-end con XTEST en Xvfb)

## DEF-005: grender3d no exponía Display*/Window → no compartible con ginput_x11

- Módulo: integración (grender3d + ginput_x11)
- Severidad: ~~degradante~~ → **RESUELTO en motor** (2026-12-23)
- Repro mínimo (antes del fix):
  ```bash
  grep -n "get_display\|get_window\|Display\|Window" modules/grender3d/grender3d.h
  # → sin resultados (contexto opaco, sin accessors X11)
  # Compilar con grender3d_get_display() → "implicit declaration"
  ```
- Esperado: que grender3d exponga el Display* y la Window para que los
  módulos de input puedan adjuntarse a la misma ventana.
- Real (antes): el contexto grender3d era opaco. No había accessors.
  El FPS probe usaba una **ventana de input separada** (320x240) como
  workaround — el mouse-look solo funcionaba sobre esa ventana pequeña,
  no sobre la ventana de render donde se veía el FPS. **Bloqueante para UX.**
- Evidencia (antes): grep vacúo en grender3d.h; error de compilación
  "implicit declaration of function 'grender3d_get_display'".
- Impacto en el FPS (antes): mouse-look restringido a una ventana
  separada de 320x240; la ventana de render (800x600) no recibía
  eventos de input para el adapter.
- **Resolución (esta ronda)**: se añadieron `grender3d_get_display()` y
  `grender3d_get_window()` a grender3d.h/.c (solo añadir, API existente
  intacta). El probe ahora adjunta ginput_x11 a la MISMA ventana de
  render. Verificación end-to-end: MotionNotify sintético en la ventana
  de render → `mouse_delta` detecta dx=30 dy=20 correctamente.
  Getters retornan NULL/0 en backend headless (sin X11).
- Decisión: **arreglado en motor** (getters añadidos, verificado)

---

## Hipótesis NO confirmadas (probadas y funcionando)

Estas hipótesis del prompt no se materializaron como defectos — el motor
las resuelve correctamente:

| Hipótesis | Resultado |
|-----------|-----------|
| Sin depth test / z-buffer | **NO confirmado** — el pipeline de grender3d tiene `depth.compare=LESS_EQUAL`, `write_enabled=true`, y el pass hace depth clear. Objetos solapados se ocluyen correctamente. |
| Vertex buffer estático → sin objetos dinámicos | **NO golpeada** — el proyectil se mueve vía model matrix (transformación por draw), no deformando vértices. La falta de API de update de VB existe pero no bloquea objetos rígidos. |
| Sin abstracción de cámara view+proj | **NO confirmada como defecto bloqueante** — view y proj se pasan por draw call y el caller las compone. Funciona; es decisión de diseño (flexibilidad), no defecto. |
| Sin frame pacing / vsync | **NO golpeada como fallo** — el loop corre sin vsync ( característica de llvmpipe). No causa malfunction en el probe. |

## Resumen de hipótesis del prompt

| # | Hipótesis | Estado |
|---|-----------|--------|
| 1 | UV descartada | **CONFIRMADA** (DEF-001) |
| 2 | Sin iluminación real | **CONFIRMADA** (DEF-002) |
| 3 | Sin abstracción de cámara | No confirmada como defecto bloqueante |
| 4 | Sin depth test | **NO confirmada** — depth test funciona |
| 5 | Sin instancing/batching | **CONFIRMADA y RESUELTA** (DEF-003 — hardware instancing; 1 draw call/frame, rendimiento llvmpipe documentado) |
| 6 | VB estático → sin dinámicos | No golpeada (model matrix basta) |
| 7 | Mouse-look sin pointer grab | **CONFIRMADA y RESUELTA** (DEF-004 — grab+warp añadidos a ginput_x11, verificado con XTEST) |
| 8 | Sin frame pacing/vsync | No golpeada como fallo |
| — | Display* no compartible | **CONFIRMADA y RESUELTA** (DEF-005 — getters añadidos en motor) |

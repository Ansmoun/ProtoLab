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
- Severidad: degradante
- Repro mínimo:
  ```bash
  ./build/demo_fps_probe --headless --frames 100 --instances 64
  # el loop dibuja 64+3 = 67 draw calls por frame
  ```
- Esperado: una API de instancing o batching para dibujar N instancias con
  1 draw call.
- Real: `grender3d_draw_mesh()` dibuja un mesh por llamada. No existe
  `grender3d_draw_instanced` ni batching. N instancias = N llamadas.
- Evidencia: `grender3d.h` — solo `grender3d_draw_mesh` (sin variante
  instanced); el probe itera N veces llamando `grender3d_draw_mesh`.
- Impacto en el FPS: overhead CPU O(N) por frame. Con 64 instancias + 3
  objetos extra = 67 draw calls/frame. Con llvmpipe es manejable, pero en
  hardware real con cientos de instancias se degradaría.
- Decisión: pendiente

## DEF-004: Mouse-look sin pointer grab+warp → se detiene en el borde

- Módulo: ginput_x11
- Severidad: degradante
- Repro mínimo: modo windowed, mover el mouse más allá del borde de la
  ventana de input. Los deltas se detienen.
  ```bash
  make -C examples/demo_fps_probe run   # ventana de input 320x240
  # mover mouse fuera de la ventana → mouse_delta deja de reportar
  ```
- Esperado: pointer grab + warp para mouse-look infinito (estándar FPS).
- Real: `ginput_x11.c` no contiene `XGrabPointer` ni `XWarpPointer`. Los
  deltas solo se generan por `MotionNotify` dentro de la ventana.
- Evidencia: `grep -n "XGrabPointer\|XWarpPointer" modules/ginput/src/ginput_x11.c`
  → sin resultados. Código del adapter no tiene grab.
- Impacto en el FPS: mouse-look se detiene cuando el cursor llega al borde
  de la ventana de input. No hay mouse-look infinito.
- Decisión: pendiente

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
| 5 | Sin instancing/batching | **CONFIRMADA** (DEF-003) |
| 6 | VB estático → sin dinámicos | No golpeada (model matrix basta) |
| 7 | Mouse-look sin pointer grab | **CONFIRMADA** (DEF-004) |
| 8 | Sin frame pacing/vsync | No golpeada como fallo |
| — | Display* no compartible | **CONFIRMADA y RESUELTA** (DEF-005 — getters añadidos en motor) |

# gdraw — Referencias (puerta 1)

Unidad de creación U-5 (ficha catálogo §6.10 #8, fase F2). Mínimo: líneas /
AABB / OBB / esferas / texto con presupuesto. Techo: persistente vs
instantáneo, profundidad debug. Fichas: qué ADOPTA y qué DESCARTA, con cita.

### G7 — Godot, "Debug drawing" (Geometry2D/3D + ImmediateMesh + `draw_line` docs)
- ADOPTA: la familia de primitivas del mínimo tal cual: líneas, cajas (AABB y
  OBB orientada), esferas wireframe y texto — Godot expone exactamente ese set
  para depurar (`Node3D.debug` + `ImmediateMesh`).
- ADOPTA: color RGBA por primitiva (no por batch): cada `add_*` lleva su
  color, como `draw_line(from, to, color, width)`.
- DESCARTA: ancho de línea y anti-aliasing por primitiva (Godot lo permite):
  en ProtoLab el ancho es del backend, no del módulo; gdraw emite geometría
  (pares de vértices), no estado de raster.

### B1 — bgfx, "Transient buffers / debug geometry"
- ADOPTA: buffers TRANSITORIOS con capacidad fija por frame y error explícito
  al llenarse (bgfx `bgfx::allocTransientVertices` falla visible, no realloc):
  gdraw usa buffers estáticos con GDB_ERR_LLENO — cero malloc, presupuesto
  predecible.
- ADOPTA: la distinción entre flujo de LÍNEAS y flujo de SÓLIDOS (bgfx separa
  topologías): gdraw mantiene dos streams (líneas y texto) consultables por
  separado; el consumidor los dibuja con la topología que le corresponde.
- DESCARTA: agrupación por view/pase de render de bgfx: en el mínimo de la
  ficha no hay pases; el orden es el de inserción, estable por construcción.

### H2 — handmade-hero (Casey Muratori, debug panels / debug primitives)
- ADOPTA: el debug draw como registro de eventos de un frame que se VUELCA
  entero: acumular en el frame y que el consumidor lea el stream completo
  (`GDB_Lines` / `GDB_Texto`); nada se dibuja "en directo" dentro del módulo.
- ADOPTA: texto como PRIMITIVAS de línea (fuente de trazo vectorial, estilo
  Hershey): en un módulo de debug no hay texturas ni atlas — cada glifo son
  segmentos, determinista y golden-able byte a byte.
- DESCARTA: la infraestructura de paneles/sliders de debug de Casey (techo de
  geditor, otra ficha).

### T3 — id Tech (debug visualization de quake/doom: r_showXXX, collision views)
- ADOPTA: primitivas de colisión VISUALES: cajas orientadas (OBB) y esferas
  wireframe con N segmentos fijos — el estándar de los visores de física de
  id Tech (el OBB se transforma con su rotación, la esfera son 3 círculos
  canónicos de 16 segmentos).
- DESCARTA: culling y LOD de debug (r_showCull como pase aparte): techo.

## Descartes globales
- Persistencia entre frames (shapes persistentes con TTL) y profundidad de
  debug (depth test propio): TECHO de la ficha, apuntado en DISENO §8.
- Cualquier dependencia de raylib: el módulo es puro C99 — la capa fina de
  render es del consumidor (precedente gnet/gstream/gprofile).

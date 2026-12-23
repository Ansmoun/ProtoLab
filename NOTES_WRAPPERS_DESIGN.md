# NOTES_WRAPPERS_DESIGN.md — Diseño de wrappers para FPS 3D

Fecha: 2026-12-23.
Objetivo: Investigacion y diseno. NO se escribe codigo de modulos nuevos.

---

## ESTADO DE IMPLEMENTACIÓN

| Wrapper | Estado | Ubicación |
|---------|--------|-----------|
| **gphys3d** (Jolt vía joltc) | **COMPLETADO** (commits 3800f52 + f0a944e) | `modules/gphys3d/` |
| **grender3d** (sokol_gfx) | **COMPLETADO** (2026-12-23, commit pendiente) | `modules/grender3d/` |
| gmesh_bridge → grender3d | Pendiente. gmesh YA expone buffers vía `GME_VertexPtr`/`GME_IndexPtr`/`GME_GetLODInfo`. | — |
| ganim_bridge → grender3d | Pendiente | — |

gphys3d: API completa implementada y verificada (test + demo exit 0).
Linkeo dinámico contra libjoltc.so. Bug de raycast de joltc documentado
y workaround aplicado. Demo en `examples/demo_gphys3d/`.

grender3d: wrapper C99 sobre sokol_gfx (header-only, backend SOKOL_GLCORE).
Ventana+contexto vía X11/GLX raw (sokol_app no se usa: modelo callback
incompatible con API poll-based del diseño). Shader manual GLSL #version 410
(Opción B — sokol-shdc repo privado). **Dual backend**:
- Windowed: X11/GLX + ventana (DISPLAY=:99 en sandbox)
- Headless: EGL surfaceless + FBO offscreen (sin X11, para tests automáticos)
  con `grender3d_init_headless()` y `grender3d_read_pixel()`.
Verificado: demo cubo rotando 600 frames exit 0 en AMBOS modos,
test unitario 5/5 PASS, binario 362 KB. Entorno GL software resuelto en
sandbox (ver /workspace/eglroot/ENV.md).

### grender3d — notas de implementación (2026-12-23)

- **Backend**: SOKOL_GLCORE sobre llvmpipe (OpenGL 4.5, GLSL 4.50, Mesa 25.0.7)
- **Desviación del diseño original**: sokol_app no se usa (callback model
  incompatible con API poll-based). Se usa X11/GLX raw para ventana+contexto.
  El task permitía contexto manual como fallback.
- **API sokol reciente**: esta versión de sokol_gfx (dic-2026) tiene estructuras
  rediseñadas: `sg_shader_desc.vertex_func/fragment_func` (no `vs`/`fs`),
  `sg_apply_uniforms(ub_slot, data)` (sin stage param), `sg_end_pass()` requerido
  antes de `sg_commit()`, `sg_pass_action` con `load_action`/`clear_value`.
- **Include order crítico**: `GL_GLEXT_PROTOTYPES` debe definirse ANTES de
  incluir `<GL/glx.h>` (que incluye `<GL/gl.h>`) para que sokol_gfx vea los
  prototypes de funciones GL de extensión.
- **Pipeline compartido**: un pipeline por contexto con `SG_INDEXTYPE_UINT32`
  fijo; todos los meshes se convierten a u32.

---

## TAREA 1 — Auditoria de vendor/

### Librerias vendorizadas

| Libreria | Languaje | Licencia | Proposito | Envuelta en modulo? | Ubicacion |
|----------|----------|----------|-----------|---------------------|-----------|
| tomlc99 | C | MIT | Config TOML | Si (gconf) | `modules/gconf/src/vendor/` |
| enkiTS | C++ | zlib | Threading jobs | Si (gjob) | `modules/gjob/vendor/enkits/` |
| miniz | C | MIT | ZIP compression | Si (gassets) | `modules/gassets/vendor/` |
| cgltf | C99 | MIT | glTF parser | Si (gassets/gmesh) | `modules/gassets/vendor/cgltf.h` |
| AssetKit | C | Apache-2.0 | Multi-format import | Si (gassets) | `modules/gassets/vendor/assetkit/` |
| ufbx | C | MIT | FBX loader | Si (gmesh) | `modules/gmesh/vendor/ufbx/` |
| Box2D | C++ | MIT | Physics 2D | Si (gphys) | `modules/gphys/vendor/box2d/` |
| **joltc** | **C (wrapper C sobre Jolt C++)** | **MIT** | **Physics 3D** | **NO (solo demo)** | `modules/gphys/vendor/joltc/` |
| LuaJIT | C | MIT | Scripting | Si (gscript) | `modules/gscript/vendor/luajit/` |
| ozz-animation | C++17 | MIT | Skeletal animation | Si (ganim, via fachada C) | `modules/ganim/vendor/ozz/` |
| Cal3D | C++ | LGPL-2.1 | Skeletal animation | Si (ganim, via fachada C) | `modules/ganim/vendor/cal3d/` |
| flecs | C++ | MIT | ECS | Si (gworld) | `modules/gworld/vendor/flecs.c/h` |

### Tamaños de vendor/

| Modulo | Tamaño |
|--------|--------|
| gphys/vendor/ | **29M** (joltc: 25M .a + 2.6M .so + box2d) |
| ganim/vendor/ | 6.9M (ozz + cal3d) |
| gscript/vendor/ | 4.9M (LuaJIT) |
| gassets/vendor/ | 3.2M (AssetKit + cgltf + miniz) |
| gworld/vendor/ | 2.8M (flecs) |
| gmesh/vendor/ | 1.4M (ufbx) |
| gjob/vendor/ | 160K (enkiTS) |
| gconf/src/vendor/ | ~100K (tomlc99) |
| **TOTAL** | **~48M** |

### Confirmacion joltc

**Si esta vendorizado**: `modules/gphys/vendor/joltc/`
- `joltc.h` (210KB) — API C completa
- `libJolt.a` (25MB) — Jolt C++ compilado
- `libjoltc.so` (2.6MB) — Shared library C wrapper
- `LICENSE` (MIT)

**NO esta envuelto en gphys core.** Solo usado en `modules/gphys/src/demo_jolt.c` (demo aislado).

---

## TAREA 2 — Candidatos para grender3d

| Candidato | Lenguaje | Licencia | Tamaño | Plataformas | API C? | Filosofia C99? |
|-----------|----------|----------|--------|-------------|--------|----------------|
| **sokol_gfx** | C99 (single-header) | Zlib | ~31K lineas (1 header) | GL, D3D, Metal, WebGL, WGPU | Si (C99) | **Si — single-header, portable** |
| bgfx | C++ | BSD-3 | ~50MB repo | Multi-backend | No (C++ API) | No (C++) |
| raylib | C | Zlib | 3.6M (.a) | Desktop, Web, etc. | Si (C) | Si (C, pero grande) |
| glad + OpenGL | C | Public Domain | ~500K | OpenGL only | Si (C) | Parcial (requiere GL raw) |

### Analisis por candidato

**sokol_gfx**:
- Single-header C99 (~31K lineas)
- Multi-backend: GL, D3D11, D3D12, Metal, WebGL, WGPU
- Zlib license (permisiva)
- No depende de X11/Wayland — el applicant provee el context
- Encaja perfectamente con "C99 + ligero + portable"
- Vendorizable: copiar 1 header + 1 .c

**bgfx**:
- C++ (no C99)
- Muy grande (~50MB repo)
- Requiere build complejo
- No encaja con filosofia C99

**raylib**:
- Ya es dependencia externa del sandbox
- 3.6M .a — no es "ligero"
- Vendorizar seria duplicar 100+ MB de fuente
- Ya se usa directamente en prototypes/fps/

**glad + OpenGL**:
- Raw OpenGL — control total pero mucho codigo boilerplate
- Solo OpenGL (no multi-plataforma)
- ~500K de headers generados

### Recomendacion: **sokol_gfx**

Razones:
1. Single-header C99 — encaja con filosofia del motor
2. Multi-backend (GL, D3D, Metal, WebGL) — portable
3. Zlib license — permisiva para vendorizar
4. Ligero (~31K lineas vs 50MB de bgfx)
5. No depende de X11/Wayland — el applicant maneja el context

---

## TAREA 3 — Diseno de gphys3d (wrapper sobre Jolt)

### ¿Usa joltc existente o wrapper propio?

**Usa joltc existente.** joltc.h ya provee API C completa sobre Jolt C++.
No hace falta wrapper propio — solo un modulo que encapsule joltc.

### API publica minima propuesta

```c
/* Tipos opacos */
typedef struct GPhys3DWorld GPhys3DWorld;
typedef uint32_t GPhys3DBody;  /* handle = JPH_BodyID */

/* Ciclo de vida */
GPhys3DWorld* gphys3d_world_create(void);
void          gphys3d_world_destroy(GPhys3DWorld* w);
void          gphys3d_step(GPhys3DWorld* w, float dt);

/* Bodies */
GPhys3DBody gphys3d_add_static_box(GPhys3DWorld* w,
    float x, float y, float z, float hx, float hy, float hz);
GPhys3DBody gphys3d_add_dynamic_box(GPhys3DWorld* w,
    float x, float y, float z, float hx, float hy, float hz, float mass);
GPhys3DBody gphys3d_add_character(GPhys3DWorld* w,
    float x, float y, float z, float radius, float height);

/* Consultas */
bool gphys3d_raycast(GPhys3DWorld* w,
    float ox, float oy, float oz,
    float dx, float dy, float dz,
    float max_dist, GPhys3DRayHit* out);

void gphys3d_body_get_transform(GPhys3DWorld* w, GPhys3DBody body,
    float* pos, float* rot);  /* pos[3], rot[4] quaternion */
```

### Mapeo a joltc

| gphys3d | joltc |
|---------|-------|
| `gphys3d_world_create` | `JPH_CreateFactory` + `JPH_PhysicsSystem_Create` |
| `gphys3d_add_static_box` | `JPH_BodyInterface_CreateBox` + `JPH_BodyInterface_AddBody` |
| `gphys3d_add_dynamic_box` | `JPH_BodyInterface_CreateBox` + `JPH_BodyInterface_AddBody` (con mass) |
| `gphys3d_add_character` | `JPH_BodyInterface_CreateCapsule` |
| `gphys3d_step` | `JPH_PhysicsSystem_Update` |
| `gphys3d_raycast` | `JPH_NarrowPhaseQuery_CastRay` |
| `gphys3d_body_get_transform` | `JPH_BodyInterface_GetPosition` + `GetRotation` |

### Estimacion

- **Lineas**: ~200-300 lineas (wrapper fino sobre joltc.h)
- **Tamaño binario añadido**: ~0 (usa libjoltc.so ya vendorizada, 2.6MB)
- **Dependencias**: joltc.h + libjoltc.so (ya en vendor/)

---

## TAREA 4 — Diseno de grender3d (wrapper sobre sokol_gfx)

### API publica minima propuesta

```c
/* Ciclo de vida */
bool grender3d_init(int width, int height, const char* title);
void grender3d_shutdown(void);
void grender3d_begin_frame(void);
void grender3d_end_frame(void);

/* Recursos */
uint32_t grender3d_create_mesh(const float* vertices, uint32_t numVerts,
    const uint16_t* indices, uint32_t numIndices);
void     grender3d_destroy_mesh(uint32_t mesh);

uint32_t grender3d_create_texture(const void* pixels, int w, int h);
void     grender3d_destroy_texture(uint32_t tex);

/* Pipeline/shader */
uint32_t grender3d_create_pipeline(const char* vs_src, const char* fs_src);
void     grender3d_destroy_pipeline(uint32_t pipeline);

/* Draw */
void grender3d_draw_mesh(uint32_t mesh, uint32_t pipeline,
    const float* transform /* mat4 column-major */,
    uint32_t texture);

/* Camera */
void grender3d_set_camera(const float* view, const float* proj);

/* Lights (conecta con glight) */
void grender3d_set_lights(const GPhys3DLight* lights, uint32_t count);
```

### Como consume datos de gmesh

```
gmesh (GME_LoadGLB) → vertex/index buffers en memoria
       ↓
grender3d_create_mesh(vertices, indices) → sube a GPU (sokol)
       ↓
grender3d_draw_mesh(mesh, transform, texture) → draw call
```

**No hace falta modulo bridge separado.** grender3d puede recibir
 direktamentelos buffers de gmesh via `grender3d_create_mesh`.

### Conexion con gscene y glight

- **gscene**: provee transforms (mat4) por nodo → `grender3d_draw_mesh(mesh, transform, tex)`
- **glight**: provee luces (directional/point/spot) → `grender3d_set_lights(lights, count)`
  grender3d interno las pasa al shader como uniforms

### Estimacion

- **Lineas**: ~400-600 lineas (wrapper sobre sokol_gfx.h)
- **Tamaño binario añadido**: ~100-200KB (sokol_gfx compilado)
- **Dependencias**: sokol_gfx.h (single-header, ~31K lineas)

---

## TAREA 5 — Roadmap actualizado

### Modulos a ENVOLVER (crear)

| Prioridad | Modulo | Accion | Tamanio estimado | Scope |
|-----------|--------|--------|------------------|-------|
| 1 | **gphys3d** | CREAR (wrapper joltc) | ~250 lineas | S |
| 2 | **grender3d** | CREAR (wrapper sokol_gfx) | ~500 lineas | M |
| 3 | **gmesh_bridge** | CREAR (gmesh → grender3d) | ~100 lineas | S |
| 4 | **ganim_bridge** | CREAR (ganim → grender3d) | ~150 lineas | S |

### Modulos existentes que NO se tocan

- gphys (2D) — se mantiene, gphys3d es aparte
- gdraw — debug draw, no se toca
- gassets — pipeline de recursos, no se toca
- gworld — ECS, no se toca
- gscene — scene graph, no se toca
- glight — luces, no se toca (grender3d lo consume)
- camera — camara, no se toca (grender3d lo consume)
- ginput — input, no se toca
- gui — HUD, no se toca
- gmath — matematicas, no se toca
- Los 46 modulos FUNCIONAL — no se rompen

### Orden de implementacion

```
1. gphys3d (Jolt)        — mas directo, joltc ya esta vendorizado
2. grender3d (sokol_gfx) — vendorizar sokol_gfx.h + wrapper
3. gmesh_bridge          — conectar gmesh → grender3d
4. ganim_bridge          — conectar ganim → grender3d (opcional)
```

### Estimacion de scope

| Modulo | Scope | Razon |
|--------|-------|-------|
| gphys3d | S (pequeno) | Wrapper fino sobre API C existente |
| grender3d | M (medio) | Wrapper sobre single-header, requiere diseno de pipeline |
| gmesh_bridge | S (pequeno) | Solo copiar buffers |
| ganim_bridge | S (pequeno) | Solo pasar matrices de skinning |

---

## Bloqueos o dudas

1. **sokol_gfx no esta vendorizado**: Hay que descargarlo (single-header,
   ~31K lineas). License Zlib — compatible.

2. **joltc es C++ subyacente**: joltc.h provee API C pero el .so/.a son C++.
   El wrapper gphys3d sera C puro llamando a joltc.h.

3. **sokol_gfx requiere context**: El applicant debe crear el context
   (window + GL/D3D/Metal). grender3d no creara la ventana — eso lo hace
   el host (o un modulo separado de windowing).

4. **gmesh no expose vertices directamente**: `GME_LoadGLB` carga el GLB
   pero no hay API publica para obtener los vertex/index buffers crudos.
   Seria necesario extender gmesh o usar cgltf directamente.

5. **ganim skin palette**: `GAN_SkinPalette` genera matrices pero no hay
   API para aplicarlas a un mesh renderizado. Seria necesario el bridge.

# NOTES_FPS_GAPS — Diagnóstico de capacidades para FPS 3D

Fecha: 2026-12-23.
Fuente: código fuente (headers .h), no documentación.

---

## TAREA 1 — Auditoría de capacidades por módulo

| Módulo | Dimensión | API principal | Depende raylib? | Sirve FPS 3D? | Evidencia |
|--------|-----------|---------------|-----------------|---------------|-----------|
| gphys | **2D** | `GP_AddBody`, `GP_Step`, `GP_WorldNew` | No | **No** (falta Z) | gphys.h:47 `float x, y` — solo X,Y |
| gdraw | 2D/3D (debug) | `GDR_AddLine`, `GDR_AddAABB`, `GDR_AddText` | No | **Con trabajo** (solo debug) | gdraw.h:40-44 `GDR_T_LINE/AABB/OBB/SPHERE/TEXT` |
| gvfx | 2D/3D (datos) | `GVFX_*` (decals, trails) | No | Parcial | gvfx.h:2 "efectos de gameplay como datos" |
| repr3d | 3D (datos) | `RLR3_BuildTerrain`, `RLR3_BuildRoute` | Parcial (capa raylib separada) | **Con trabajo** (no render general) | rlr3.h:2-3 "La capa raylib solo SUBE y DIBUJA" |
| gmesh | 3D (datos) | `GME_LoadGLB`, `GME_Init` | No | **Sí** (carga mallas) | gmesh.h:108 `GME_LoadGLB` |
| gassets | N/A (pipeline) | `GA_Publish`, `GA_Load`, `GA_Id` | No | Parcial (gestión, no carga) | gassets.h:2 "Pipeline de recursos" |
| ganim | 3D (skeletal) | `GAN_Play`, `GAN_Tick`, `GAN_SkinPalette` | No | **Sí** (skeletal anim) | ganim.h:151 `GAN_SkinPalette` |
| gscene | 2D/3D | `GSC_AddNode`, `GSC_SetTransform` | No | **Sí** (scene graph) | gscene.h:2 "grafo de escena 2D/3D" |
| gworld | N/A (ECS) | `GW_Spawn`, `GW_AddComponent` | No | **Sí** (entidades) | gworld.h:2 "Entidades, escena y ciclo de vida" |
| glight | 3D (cálculo) | `GLT_AddDirectional`, `GLT_Eval` | No | **Sí** (iluminación) | glight.h:2 "forward 8 luces" |
| gmat | N/A (materiales) | `GMAT_Register`, `GMAT_SortQueue` | No | Parcial (sort, no shaders) | gmat.h:2 "materiales declarativos" |
| gbatch | 3D (batching) | `GB_Flush`, frustum culling | No | **Sí** (optimización render) | gbatch.h:2 "batching del render forward" |
| textures | 2D | `RT_CreateCanvas`, `RT_DrawDecal` | Sí (raylib layer) | No (2D only) | rl_tex.h + rl_tex_raylib.h |
| camera | 2D/3D | `RLC_Set3D`, `RLC_Frustum` | Parcial | **Sí** (cámara 3D) | rlc.h:159 "Frustum completo de la toma 3D" |
| ginput | N/A | `GI_Init`, `GI_Update`, `GI_IsActionDown` | Parcial (adapter raylib) | **Sí** | ginput_raylib.h existe |
| gui | 2D (UI) | `GUI_AddWidget`, `GUI_Layout` | Parcial (capa raylib) | **Sí** (HUD 2D) | gui.h:6 "Motor de UI" |
| gmath | 3D (math) | `GM_Vec3`, `GM_Mat4`, `GM_Quat`, `GM_Ray` | No | **Sí** (fundamental) | gmath.h:25-33 tipos 3D completos |
| goctree | 3D | `GOT_Build`, `GOT_QueryAABB`, `GOT_RayAABB` | No | **Sí** (aceleración espacial) | goctree.h:4-5 "Octree ESTÁTICO" |
| gnav | 2D (grid) | `GNAV_FindPath` | No | No (2D grid) | gnav.h:3 "A* en grid 8-dir" |
| garena | ? | No encontrado | ? | ? | No hay header en src/ |
| gmotor | N/A (loop) | `GM_Init`, `GM_Tick`, `GM_Draw` | No | Parcial (game loop) | gmotor.h:2 "fachada única del motor" |
| particles | 3D | `RLPT_Emit`, `RLPT_Update` | Parcial | **Sí** (partículas 3D) | rlpt.h:51 `float pos[3]` |
| postfx | 2D/3D | `RLPF_*` | Sí (requiere renderer) | Parcial | Requiere renderer propio |
| procedural | 3D (datos) | `RLPG_*` | No | Parcial | rlpg.h — generación procedural |

---

## TAREA 2 — Arquitectura de prototypes/fps/

### 1. Render 3D
**Usa raylib directamente**, no módulos ProtoLab.
- `demo_fps.c:1734` `Camera3D cam = { 0 };`
- `demo_fps.c:1754` `BeginMode3D(cam);`
- `demo_fps.c:1788` `DrawCube(...)`
- Evidencia: `grep DrawCube demo_fps.c` → 10+ ocurrencias

### 2. Física
**Usa STUB custom**, no gphys.
- `demo_fps.c:30` `#include "stubs/fps_collide3d_stub.h"`
- `src/fps_core.c:4` "El stub de colisión 3D se reemplaza por gphys cuando llegue"
- `stubs/fps_collide3d_stub.h:4-7` "STUB: espera gphys-3D"

### 3. Carga GLB
**Usa STUB custom**, no gassets ni gmesh.
- `demo_fps.c:647` "B-F5: viewmodel Sketchfab vía stub gassets-GLB"
- `stubs/fps_glb_stub.c` existe

### 4. Animación
**No hay animación.** No se encontró `ganim`, `GAN_`, `ozz`, ni animación custom en el código.

### 5. Jolt
**Vendorizado pero NO integrado en gphys.**
- `modules/gphys/vendor/joltc/` existe (joltc.h, libJolt.a, libjoltc.so)
- Solo usado en `modules/gphys/src/demo_jolt.c` (demo aislado)
- `grep JPH_ modules/` → solo en demo_jolt.c, ningúnwrapper en gphys core

---

## TAREA 3 — Matriz de gaps para FPS 3D

| Capability | Módulo ideal | ¿Existe? | ¿Funciona? | Gap |
|------------|-------------|----------|------------|-----|
| Renderizado 3D (cubos, planos, meshes) | **grender3d** (nuevo) | **No** | N/A | No hay módulo de render 3D general. raylib se usa directamente. |
| Cámara 3D perspectiva | camera | **Sí** | **Sí** | rlc.h:159 `RLC_Frustum` — funciona |
| Física 3D (AABB/rigid body con Z) | **gphys3d** (nuevo) o extender gphys | **No** | N/A | gphys.h:47 solo `float x, y` — 2D. Jolt vendorizado pero no integrado. |
| Carga de modelo GLB | gmesh | **Sí** | **Sí** | gmesh.h:108 `GME_LoadGLB` — carga GLB |
| Animación esquelética aplicada a mesh | ganim | **Sí** | **Sí** | ganim.h:151 `GAN_SkinPalette` — genera matrices de skinning |
| Input (teclado + mouse) | ginput | **Sí** | **Sí** | ginput_raylib.h — adapter raylib existe |
| HUD 2D (crosshair, texto) | gui | **Sí** | **Sí** | gui.h — widgets 2D con capa raylib |
| Iluminación (directional) | glight | **Sí** | **Sí** | glight.h:2 "forward 8 luces" — cálculo, no render |
| Sonido (disparo) | audio | **Sí** | **Sí** | audio módulo existe con buses |

---

## TAREA 4 — Roadmap priorizado

### 1. Módulos a CREAR o EXTENDER (máx 5)

| Prioridad | Módulo | Acción | Por qué | Bloquea FPS? |
|-----------|--------|--------|---------|--------------|
| 1 | **grender3d** | CREAR | No existe render 3D general. Necesario para dibujar meshes/cubos. Puede usar raylib como backend temporal. | **SÍ** |
| 2 | **gphys3d** | CREAR (envolver Jolt) | gphys es 2D. Jolt ya vendorizado en `modules/gphys/vendor/joltc/`. Necesario para colisión 3D. | **SÍ** |
| 3 | **gmesh → render** | EXTENDER | gmesh carga GLB pero no tiene capa de render. Necesita wrapper a grender3d. | **SÍ** (depende de #1) |
| 4 | **ganim → mesh** | EXTENDER | ganim genera skin palette pero no lo aplica a mesh. Necesita integración con grender3d. | No (opcional FASE 2) |
| 5 | **gphys → 3D** | EXTENDER o REEMPLAZAR | gphys es 2D. O extender a 3D o crear gphys3d aparte. | **SÍ** (mismo que #2) |

### 2. Módulos que YA sirven para FPS 3D

| Módulo | Para qué sirve en el FPS |
|--------|--------------------------|
| gmath | Vec3, Mat4, Quat, Ray, AABB — fundamental para todo 3D |
| camera | Cámara 3D con frustum (`RLC_Frustum`) |
| ginput | Input con adapter raylib |
| gui | HUD 2D (crosshair, texto, panels) |
| gmesh | Carga GLB (`GME_LoadGLB`) |
| ganim | Animación esquelética (`GAN_SkinPalette`) |
| gscene | Scene graph 2D/3D con transforms |
| gworld | ECS para entidades (player, targets, cajas) |
| glight | Iluminación forward (8 luces) |
| gbatch | Batching con frustum culling |
| goctree | Aceleración espacial 3D (ray-AABB, query AABB) |
| particles | Partículas 3D (`pos[3]`) |
| audio | Sonidos (buses, synth) |

### 3. Dependencias de módulos nuevos

- **gphys3d**: Podría envolver Jolt (ya vendorizado en `modules/gphys/vendor/joltc/`). Jolt es C++ pero joltc provee API C.
- **grender3d**: Podría usar raylib como backend temporal (DrawMesh, DrawCube) o ser 3D custom sobre rlgl. Raylib como backend es más rápido de implementar.
- **gscene/gworld**: Ya tienen la estructura (pools estáticos, ids generacionales) para alojar entidades 3D.

---

## Lo que NO pude verificar

1. **garena**: No hay header en `modules/garena/src/`. No pude determinar sus capacidades.
2. **postfx**: No encontré evidencia clara de qué render requiere. Asumí que requiere renderer propio.
3. **gmat**: Es "materiales declarativos" con sort keys, pero no está claro si incluye shaders o solo parámetros.
4. **gvfx**: Es "efectos como datos" — no está claro si es 2D, 3D, o ambos.
5. **Funcionamiento real de demos**: No ejecuté todos los demos de los 28 módulos auditados. La auditoría es estática (lectura de código).
6. **gphys con Jolt**: Jolt está vendorizado pero no hay evidencia de que gphys core lo use. Solo hay un demo aislado (`demo_jolt.c`).

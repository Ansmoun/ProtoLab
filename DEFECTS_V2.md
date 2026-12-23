# DEFECTS_V2.md — Sonda de integración del probe FPS v2

Fecha: 2026-12-23.
Estado: **hipótesis registradas antes de implementar los casos; resultados
al final**. No se arregla ningún defecto en esta ronda. Las entradas se
actualizan con evidencia real o se marcan como no confirmadas.

## Inventario y compatibilidad preliminar

| Módulo | Adapter/backend | API clave para el renderer | Modelo y compatibilidad con el loop | Demo headless verificado |
|---|---|---|---|---|
| ganim | Fachadas C++ ozz/Cal3D y lector GLB; sin adapter a grender3d | `GAN_LoadGLB`, `GAN_Play`, `GAN_Tick`, `GAN_GetWorld`, `GAN_SkinPalette` | Poll `GAN_Tick(dt)`; productor de poses, sin skinning GPU | Sí: `make -C modules/ganim demo` (8/8) |
| glight | Ninguno; núcleo CPU | `GLT_Add`, `GLT_Get`, `GLT_Eval`, `GLT_EvalAll` | Consulta pura por punto; no hay parámetros de shader ni pipeline de luces | Sí: `make -C modules/glight demo` (9/9) |
| gui | Capa raylib solo en demos; sin adapter a grender3d | `GUI_Define`, `GUI_Resolve`, `GUI_MeasureText`, `GUI_WrapText`, `GUISdfRaster` | Layout y entrada por poll; no ofrece texto renderizado ni draw calls | Sí: `make -C modules/gui demo` (7/7) |
| gscene | El host posee `GSCWorld` y usa `gmath`; sin backend gráfico | `GSC_AddNode`, `GSC_Tick`, `GSC_GetWorldMatrix` | Poll/resolve por frame; `GM_Mat4.m[16]` colonne-major compatible con model matrix | Sí: `make -C modules/gscene demo` |
| gworld | Núcleo ECS genérico; flecs vendorizado como alternativa, sin adapter de física/render | `GW_RegisterType`, `GW_Attach`, `GW_Get`, `GW_Query*` | El host ordena tick, física y render; requiere componentes y sincronización explícitas | Sí: `make -C modules/gworld demo` |

## Hipótesis iniciales (antes de implementar)

| DEF | Módulo | Hipótesis | Repro mínimo esperado |
|---|---|---|---|
| DEF-006 | ganim→grender3d | No hay bridge de skinning GPU: ganim produce poses/paleta, pero grender3d solo acepta buffers pos+color y matrices de modelo. | Cargar un GLB animado del repo, reproducir 60 ticks y tratar de dibujar la malla deformada; se espera pixel cambiante, pero falta la API de skinning. |
| DEF-007 | glight→grender3d | El shader no acepta luces ni normales; glight solo evalúa escalares en CPU. | Añadir una luz direccional y comparar el pixel del objeto con/sin luz; se espera cambio, pero no hay parámetros de luz. |
| DEF-008 | gui→grender3d | No hay rasterización de texto, texturas de fuente ni overlay 2D en grender3d. | Dibujar `HP: 100` en una esquina y leer ese pixel; se espera texto, pero la API pública no ofrece draw de texto. |
| DEF-009 | gscene→grender3d | Hipótesis de compatibilidad: el orden o layout de la matriz mundial podría no coincidir al pasarla como model matrix. | Crear un nodo con transform, obtener `GSC_GetWorldMatrix` y dibujar; se espera que el transform se aplique y el pixel cambie. |
| DEF-010 | gworld+gphys3d→grender3d | Hipótesis de integración: gworld no ejecuta física ni sincroniza transforms automáticamente; el host debe registrar componentes y hacer el sync. | Crear una entidad con transform+física, ejecutar stepping y dibujar; se espera que gphys3d mueva la entidad y grender3d la dibuje en la nueva posición. |

## Reglas de la sonda

- No modificar los módulos para hacer pasar los casos.
- No sustituir skinning, iluminación o texto por workarounds visuales.
- Conservar el comportamiento v1 por defecto; los casos nuevos serán opt-in.
- Toda entrada confirmada necesitará repro, esperado, real y severidad.

## Resultados de la ronda

### DEF-006: ganim→grender3d — falta el bridge de skinning GPU

- Módulo: ganim→grender3d
- Severidad: **bloqueante para el caso de malla esquelética**
- Repro mínimo: cargar `prototypes/fps/assets/soldier_tactical.glb` con
  `GAN_LoadGLB`, reproducir el primer clip durante 60 ticks y tratar de
  transferir `GAN_SkinPalette` al renderer.
- Esperado: la malla se deforma y el pixel cambia durante la animación.
- Real: el loader y el runtime sí funcionan: con la configuración por
  defecto cargan 64 huesos (tope `maxBones`) y 10 clips; con `maxBones=256`
  cargan 71. En ambos casos `paletteChanged=yes` después de 60 ticks.
  Sin embargo, `grender3d` solo
  crea buffers pos+color y recibe model/view-projection matrices; no tiene
  palette de huesos, skinning ni actualización de vértices deformados.
  No se implementó un draw porque requeriría modificar `grender3d`, lo que
  está prohibido en esta ronda.
- Evidencia: ejecución temporal de `GAN_LoadGLB` + `GAN_Play` + 60
  `GAN_Tick` + `GAN_SkinPalette`; salidas `bones=64` (por defecto) y `bones=71`
  (presupuesto ampliado), ambas con `paletteChanged=yes`.
  API de ganim en `modules/ganim/src/ganim.h:133-151`; API de renderer en
  `modules/grender3d/grender3d.h:58-87`.
- Impacto en el FPS: se pueden calcular poses, pero no dibujar un personaje
  esqueleicamente animado con el pipeline actual.
- Decisión: pendiente; no se aplicó workaround de root motion o cápsulas.

### DEF-007: glight→grender3d — el shader no recibe iluminación

- Módulo: glight→grender3d
- Severidad: **bloqueante para el caso de luz direccional**
- Repro mínimo: registrar una `GLT_DIRECTIONAL` y comparar el pixel de un
  objeto con/sin luz usando el pipeline actual.
- Esperado: el pixel cambia por la contribución de la luz.
- Real: `glight` funciona como núcleo CPU (`make -C modules/glight demo` =
  9/9), pero sus APIs `GLT_Eval`/`GLT_EvalAll` devuelven escalares en CPU.
  Los shaders de `grender3d` solo tienen `mvp`/`view_proj` y atributos
  pos+color; no hay normales, luces ni uniforms de iluminación. No se
  modificó el shader para producir un cambio artificial de pixel.
- Evidencia: `modules/glight/src/glight.h:56-75` y
  `modules/grender3d/grender3d.c:35-70,303-310,352-357`.
- Impacto en el FPS: no hay iluminación real integrable sin extender el
  renderer y el vertex format; relacionado con DEF-002.
- Decisión: pendiente.

### DEF-008: gui→grender3d — no hay rasterización de texto ni overlay 2D

- Módulo: gui→grender3d
- Severidad: **bloqueante para el caso HUD de texto**
- Repro mínimo: dibujar `HP: 100` en una esquina y leer ese pixel antes y
  después.
- Esperado: la esquina contiene texto y no el clear color.
- Real: `gui` resuelve layout y métricas (`make -C modules/gui demo` = 7/7),
  pero no ofrece una función de draw de texto. La demo visual usa
  `DrawText` de raylib directamente (`examples/gui/demo_visual.c:42`).
  `grender3d` no tiene texturas de fuente, pipeline 2D u overlay; no se
  construyó texto procedural como sustituto.
- Evidencia: `modules/gui/src/gui.h:75-105` (métricas, sin render) y
  `examples/gui/demo_visual.c:42` (rasterización externa).
- Impacto en el FPS: el HUD no puede integrarse con el pipeline actual
  sin añadir rasterización/texturas y una ruta 2D.
- Decisión: pendiente.

### DEF-009: gscene→grender3d — hipótesis de layout no confirmada

- Módulo: gscene→grender3d
- Severidad: **no confirmada; compatibilidad verificada**
- Repro mínimo: nodo con transform → `GSC_GetWorldMatrix` →
  `grender3d_draw_mesh` → readback antes/después.
- Esperado: la matriz mundial se aplica como model matrix.
- Real: el caso V2 `--case-gscene --headless` terminó con exit 0. Antes:
  x=0, pixel `RGBA(126,126,210,255)`; después de mover el nodo a x=3:
  pixel `RGBA(38,43,51,255)` (clear color). `GM_Mat4.m[col*4+row]` coincide
  con el layout colonne-major esperado por grender3d.
- Evidencia: `modules/gmath/src/gmath.h:27`,
  `modules/gscene/src/gscene_core.c:523-530` y log del caso V2.
- Impacto en el FPS: ninguno detectado en este caso mínimo.
- Decisión: no hay defecto que abrir; no se modificó ningún módulo.

### DEF-010: gworld+gphys3d→grender3d — sync de física debe hacerla el host

- Módulo: gworld+gphys3d→grender3d
- Severidad: **degradante (limitación de integración)**
- Repro mínimo: entidad con componente transform+body, stepping de
  `gphys3d`, sync del componente y draw con grender3d.
- Esperado: la física actualiza la posición y el renderer la muestra.
- Real: el caso V2 `--case-gworld --headless` terminó con exit 0. Antes:
  y=4, pixel clear `RGBA(38,43,51,255)`; después de 180 steps: y≈0 y pixel
  `RGBA(126,126,210,255)`. Funciona con APIs públicas, pero el host debe
  registrar el componente y llamar `gphys3d_body_get_transform` para
  sincronizarlo; `gworld` no ejecuta física ni hace ese sync automáticamente.
- Evidencia: log del caso V2 y `modules/gworld/README.md:71` (sin física).
- Impacto en el FPS: integración posible, pero requiere una fase explícita
  input → física → sync ECS → render en el host.
- Decisión: pendiente como limitación documentada; no se modificó gworld.

## Casos no implementados por bloqueo

- **ganim**: no se hizo un draw con root motion o cápsulas para simular
  skinning; sería un workaround que ocultaría DEF-006.
- **glight**: no se moduló el color en CPU para simular luz; ocultaría
  DEF-007/DEF-002.
- **gui**: no se generó texto procedural como mesh o textura; ocultaría
  DEF-008.

## Nota de assets animados

- `bot_soldier.glb`: `GAN_LoadGLB` devuelve 53 huesos y 0 clips porque su
  animación `Armature|Standing` tiene un solo keyframe en `t=0` (duración
  cero). Es una particularidad del asset, no una prueba de skinning.
- `soldier_tactical.glb`: 10 clips y `paletteChanged=yes` después de 60
  ticks; carga 64 huesos con el presupuesto por defecto y 71 con
  `maxBones=256`.
- `arms_psx.glb`: 59 huesos y 18 animaciones en el GLB; `rest` tiene duración
  cero, dejando 17 clips válidos. Con la configuración por defecto
  (`maxClips=16`) el runtime crea 16; con `maxClips=32` crea 17, pero
  `GANLoadResult` solo enumera 16 nombres. La paleta cambió en ambos casos.

### DEF-011: ganim oculta clips por presupuesto y capacidad de enumeración

- Módulo: ganim (lector GLB)
- Severidad: **degradante (pérdida silenciosa de clips)**
- Repro mínimo: cargar `prototypes/fps/assets/arms_psx.glb` y comparar el
  número de animaciones del GLB, `GANLoadResult.clips` y
  `GAN_GetStats()->clips`, con configuración por defecto y con
  `maxClips=32`.
- Esperado: todos los clips válidos queden enumerados o se reporte
  explícitamente la truncación o el presupuesto agotado.
- Real: el GLB contiene 18 animaciones; `rest` se omite por duración cero,
  dejando 17 clips válidos. Con la configuración por defecto
  (`maxClips=16`), `GAN_LoadGLB` retorna OK y el runtime crea solo 16, sin
  reportar el clip omitido. Con `maxClips=32`, el runtime crea 17, pero
  `GANLoadResult.clipNames` tiene capacidad 16 y el loader solo escribe
  mientras `out->clips < 16`; `ArmsRig|relax` queda fuera de la enumeración.
- Evidencia: `modules/ganim/src/ganim_glb.h:13-18` y
  `modules/ganim/src/ganim_glb.c:650-655`. Salidas temporales: configuración
  por defecto `GAN_LoadGLB ... clips=16` y `GAN stats ... clips=16`; con
  `maxClips=32`, `GAN_LoadGLB ... clips=16` y `GAN stats ... clips=17`.
- Impacto en el FPS: un caller puede omitir `ArmsRig|relax` por el tope de
  clips o no descubrirla en `clipNames` aunque exista en el runtime.
- Decisión: pendiente; no se amplió la API ni se modificó el loader.

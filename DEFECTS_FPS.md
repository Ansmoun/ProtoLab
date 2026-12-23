# Defectos del FPS integrador

## DEF-013: gmesh cargaba solamente `meshes[0]` del GLB

- Módulo: gmesh
- Severidad: bloqueante; **RESUELTO en motor**
- Repro mínimo: cargar `prototypes/fps/assets/weapon_ak47.glb` con
  `GME_LoadGLB(mesh, 0, data, n)` y comparar `GME_GetLODInfo(mesh, 0)` con
  el número de meshes y accesores POSITION del JSON GLB.
- Esperado: el viewmodel completo del AK-47, con todos sus meshes y
  primitivas.
- Real anterior: el GLB contiene 16 meshes y 668 vértices en total;
  `GME_LoadGLB` devolvía solamente `meshes[0]`, con 60 vértices y 90 índices.
  El loader ejecutaba `js_elem(&meshes, 0, &meshObj)` y no iteraba los demás
  meshes.
- Resolución: el loader itera todos los meshes y primitivas en las pasadas de
  validación y materialización, concatenando vértices e índices con re-baseo
  global. La API pública y el layout de vértice no cambian. No se aplican
  transformaciones de nodo/grafo de escena; se conservan las coordenadas locales de
  cada mesh.
- Evidencia posterior:
  * `weapon_ak47.glb`: 668 vértices y 1059 índices (antes 60/90).
  * `props_barriles_cajas.glb`: 513 vértices y 1164 índices (antes 251/528).
  * `arms_psx.glb`, caso de un solo mesh: 758 vértices y 3528 índices.
  * Comparación byte a byte de vértices e índices contra los accessors del
    GLB, incluidos los offsets entre meshes: correcta.
  * `make -C modules/gmesh test`: 210 checks, 0 fallos.
- Impacto en el FPS: el viewmodel ya no queda truncado a `meshes[0]`.
- Pixel del probe v1 en sandbox llvmpipe: cambió de `RGBA(126,141,210,255)`
  a `RGBA(127,127,253,255)` tras DEF-013. El probe no tiene aserción de pixel
  hardcoded y sigue terminando con exit 0. El cambio es diagnóstico: ahora se
  cargan los 4 meshes del GLB de props (513 vértices) en lugar de
  `meshes[0]` (251 vértices para este asset; el AK pasó de 60 a 668).
- Decisión: **RESUELTO en motor; merge multi-mesh aplicado.**

## DEF-014: gphys3d no permitía controlar el personaje ni identificar el cuerpo del raycast

- Módulo: gphys3d
- Severidad: bloqueante para el control richiesto; **RESUELTO en motor**
- Repro mínimo anterior: revisar `modules/gphys3d/gphys3d.h` y ejecutar un
  raycast contra un cuerpo; inspeccionar `result.body` en
  `modules/gphys3d/gphys3d.c`.
- Esperado: API pública para aplicar velocidad o impulso al personaje y
  devolver el cuerpo alcanzado por el raycast.
- Real anterior: la API no exponía velocidad, impulso ni `set_transform`, y
  `result.body` se asignaba siempre a `NULL` porque el wrapper no mapeaba el
  `BodyID` de Jolt al `gphys3d_body_t`.
- Resolución raycast: se usa la opción de `user_data` de joltc, disponible en
  la API vendorizada. Cada body registra su puntero wrapper al crearse y el
  raycast recupera ese puntero a partir de `rayResult.bodyID`.
- Resolución velocidad/impulso: se añaden
  `gphys3d_body_set_linear_velocity`,
  `gphys3d_body_get_linear_velocity` y `gphys3d_body_apply_impulse`, usando
  `JPH_BodyInterface_SetLinearVelocity`, `GetLinearVelocity` y `AddImpulse`.
  `gphys3d_add_character` crea un body dinámico con cápsula, no un
  controlador `JPH_Character`; la API nueva opera sobre ese body.
- Evidencia posterior:
  * Test A: `hit=1`, `body != NULL` y `body == body del static_box`.
  * Test B: velocidad `(0,0,5)` leída correctamente y la caja se movió en z.
  * Test C: impulse `(10,0,0)` produjo desplazamiento en x.
  * Validación de NULL sin crash; pruebas específicas: PASS.
- Decisión: **RESUELTO en motor; raycast y API de movimiento aplicados.**

## DEF-015: grender3d no tiene pipeline 2D ni texto para el HUD

- Módulo: grender3d
- Severidad: degradante
- Estado: **PENDIENTE / diferible**
- Repro mínimo: revisar la API pública de `modules/grender3d/grender3d.h` y
  buscar funciones de líneas 2D, quads 2D o texto.
- Esperado: crosshair centrado y contador de bajas visible como texto/HUD.
- Real: la API expone exclusivamente meshes 3D, view/proj/model y llamadas de
  dibujo; no expone pipeline 2D, líneas de debug ni rasterización de texto.
- Evidencia: `modules/grender3d/grender3d.h`.
- Impacto en el FPS: se omite el crosshair y las bajas se imprimen como
  `kills=N` por stdout cada 60 frames, la alternativa permitida por el diseño.
- Decisión: pendiente

## Resumen

| Defecto | Estado |
|---|---|
| DEF-013 | RESUELTO: merge multi-mesh en gmesh |
| DEF-014 | RESUELTO: body en raycast + velocidad/impulso |
| DEF-015 | PENDIENTE / diferible: HUD 2D y texto |

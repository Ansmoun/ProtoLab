# Defectos del FPS integrador

## DEF-013: gmesh carga solamente `meshes[0]` del GLB del arma

- Módulo: gmesh
- Severidad: bloqueante
- Repro mínimo: cargar `prototypes/fps/assets/weapon_ak47.glb` con
  `GME_LoadGLB(mesh, 0, data, n)` y comparar `GME_GetLODInfo(mesh, 0)` con
  el número de meshes y accesores POSITION del JSON GLB.
- Esperado: el viewmodel completo del AK-47, con todos sus meshes y
  primitivas.
- Real: el GLB contiene 16 meshes y 668 vértices en total; `GME_LoadGLB`
  devuelve solamente `meshes[0]`, con 60 vértices y 90 índices. El loader hace
  `js_elem(&meshes, 0, &meshObj)` y no itera los demás meshes ni aplica sus
  transformaciones de nodo.
- Evidencia: `modules/gmesh/src/gmesh_core.c:539-542`; resultado real del
  chequeo temporal: `fmt=0x7 stride=32 verts=60 indices=90`. El JSON del asset
  contiene `Object_0` a `Object_15`, con 668 vértices y 1059 índices en total.
- Impacto en el FPS: el viewmodel queda incompleto; no se puede implementar
  el arma requerida sin inventar una carga paralela o cambiar el asset. La
  implementación se detuvo antes de escribir `main.c`.
- Decisión: pendiente

## DEF-014: gphys3d no permite controlar el personaje ni identifica el cuerpo del raycast

- Módulo: gphys3d
- Severidad: degradante para la aproximación cinemática; bloqueante para
  física de cuerpo rígido real del jugador
- Repro mínimo: revisar `modules/gphys3d/gphys3d.h:21-49` y ejecutar un
  raycast contra un cuerpo; inspeccionar `result.body` en
  `modules/gphys3d/gphys3d.c:235-246`.
- Esperado: API pública para aplicar velocidad o impulso, o `set_transform`,
  al personaje y devolver el cuerpo/etiqueta alcanzado por el raycast.
- Real: la API solo expone crear cuerpos, obtener transforms, avanzar el
  mundo y hacer raycasts. No hay velocidad, impulso ni `set_transform`; además
  `result.body` se asigna siempre a `NULL` porque joltc no provee búsqueda por
  BodyID.
- Evidencia: `gphys3d.h:32-49` y `gphys3d.c:244-246`.
- Impacto en el FPS: no se puede implementar movimiento de cuerpo rígido real
  de la cápsula ni identificar targets mediante `raycast.body`. Sería necesaria
  una aproximación del código llamador con teletransporte incremental, colisión por
  raycast y AABB de gmath, documentada como limitación.
- Decisión: pendiente

## DEF-015: grender3d no tiene pipeline 2D ni texto para el HUD

- Módulo: grender3d
- Severidad: degradante
- Repro mínimo: revisar la API pública de `modules/grender3d/grender3d.h` y
  buscar funciones de líneas 2D, quads 2D o texto.
- Esperado: crosshair centrado y contador de bajas visible como texto/HUD.
- Real: la API expone exclusivamente meshes 3D, view/proj/model y llamadas de dibujo;
  no expone pipeline 2D, líneas de debug ni rasterización de texto.
- Evidencia: `modules/grender3d/grender3d.h:35-99`.
- Impacto en el FPS: se omite el crosshair y las bajas se imprimen como
  `kills=N` por stdout cada 60 frames, la alternativa permitida por el diseño.
- Decisión: pendiente

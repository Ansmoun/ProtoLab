# Defectos del FPS integrador — examples/demo_fps

Este archivo documenta el estado local del MVP en `examples/demo_fps/`.
No modifica el registro general del motor.

## DEF-013: gmesh cargaba solamente `meshes[0]` del GLB

- Módulo: gmesh
- Severidad: bloqueante; **RESUELTO en motor**
- Resolución: `GME_LoadGLB` concatena todos los meshes y primitivas con
  re-baseo de índices. No aplica transforms de nodo/grafo de escena.
- Evidencia: `weapon_ak47.glb` pasa de 60/90 a 668 vértices/1059 índices;
  `props_barriles_cajas.glb` pasa de 251/528 a 513/1164. Los 210 checks de
  gmesh pasan.
- Impacto en este MVP: el viewmodel usa el AK completo y los targets usan el
  mesh completo de props. La limitación de transforms queda en DEF-018.

## DEF-014: raycast sin body y sin API de movimiento

- Módulo: gphys3d
- Severidad: bloqueante; **RESUELTO en motor**
- Resolución: el raycast devuelve el `gphys3d_body_t` correspondiente y la API
  pública expone `set_linear_velocity`, `get_linear_velocity` y
  `apply_impulse`.
- Evidencia: tests específicos de identidad del body, velocity e impulse pasaron;
  el MVP los consume sin inventar APIs.

## DEF-015: HUD textual sin pipeline 2D

- Módulo: grender3d
- Severidad: degradante
- Estado: **PENDIENTE / diferible**
- Real: grender3d no expone rasterización de texto ni pipeline 2D. El MVP
  imprime `kills=N` por stdout cada 60 frames y al registrar una muerte.
- Decisión: pendiente; no se implementó HUD textual en esta ronda.

## DEF-016: crosshair no dibujable con grender3d

- Módulo: grender3d / integración del FPS
- Severidad: cosmético
- Estado: **PENDIENTE**
- Real: la API del wrapper no expone debug lines ni un pipeline 2D para dibujar
  un crosshair. El MVP lo omite y lo informa al iniciar.
- Esperado: dos líneas cruzadas en el centro.
- Decisión: pendiente de una API de debug draw o de un quad 2D.

## DEF-017: viewmodel puede clipear contra geometría cercana

- Módulo: integración del FPS / grender3d
- Severidad: cosmético
- Estado: **LIMITACIÓN CONOCIDA**
- Real: el AK se dibuja con la misma projection que el mundo y sin un viewmodel
  con FOV separado. Al acercarse a una pared puede intersectarla.
- Esperado: viewmodel estable sin clipping.
- Decisión: aceptado para el MVP; requiere una pasada de viewmodel separada.

## DEF-018: merge de GLB no aplica transforms de escena

- Módulo: gmesh / assets
- Severidad: degradante
- Estado: **LIMITACIÓN CONOCIDA**
- Real: DEF-013 concatena los buffers en coordenadas locales, pero no aplica los
  transforms de nodo ni del grafo de escena. `props_barriles_cajas.glb` contiene
  cuatro meshes (barril, caja, crate y barril de combustible); cada instancia del
  MVP es ese mesh completo, no necesariamente un barril aislado ni la disposición
  original de la escena.
- Esperado: targets individuales con la transformación de escena del GLB.
- Decisión: documentado; el caller solo aplica centrado/orientación fija para
  hacer visible el asset.

## DEF-019: la cápsula dinámica se vuelca al aplicar velocity horizontal

- Módulo: gphys3d / integración del FPS
- Severidad: degradante
- Estado: **APROXIMACIÓN EN EL CALLER**
- Repro mínimo: crear el body con `gphys3d_add_character`, aplicar velocity
  horizontal y stepping; en las pruebas el cuerpo terminó inclinado
  (y aproximadamente -0.22).
- Real: el MVP usa una caja dinámica alta de medios `(0.3,0.9,0.3)` en lugar de
  la cápsula. No hay API pública de bloqueo de rotación para corregir la cápsula.
- Esperado: cápsula estable para un character controller.
- Decisión: aproximada en el caller; no se modificó gphys3d en esta ronda.

## DEF-020: salto sin consulta de suelo e impulse escalado empíricamente

- Módulo: gphys3d / integración del FPS
- Severidad: degradante
- Estado: **LIMITACIÓN CONOCIDA**
- Real: gphys3d no expone una consulta `grounded` ni masa efectiva pública. El
  MVP detecta el flanco de Space, aplica un impulse vertical de 3200 y no
  comprueba si el jugador está en el suelo.
- Evidencia: impulsos pequeños no producían un salto visible; 3200 produjo un
  desplazamiento vertical medible en las pruebas del caller.
- Esperado: salto condicionado a contacto con el suelo y masa conocida.
- Decisión: aproximado para el MVP; requiere API de contacto/masa en gphys3d.

## Resumen

| Defecto | Estado |
|---|---|
| DEF-013 | RESUELTO en motor: merge multi-mesh |
| DEF-014 | RESUELTO en motor: raycast body + velocity/impulse |
| DEF-015 | PENDIENTE / diferible: HUD textual |
| DEF-016 | PENDIENTE: crosshair sin debug draw/2D |
| DEF-017 | LIMITACIÓN CONOCIDA: clipping del viewmodel |
| DEF-018 | LIMITACIÓN CONOCIDA: transforms de GLB no aplicados |
| DEF-019 | APROXIMACIÓN: caja dinámica en lugar de cápsula |
| DEF-020 | LIMITACIÓN CONOCIDA: salto escalado y sin grounded |

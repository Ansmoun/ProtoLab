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
  imprime `kills=N` por stdout cada 60 frames en modo normal y al registrar una
  muerte; con `--debug` se suprimen los kills periódicos para no llenar el log.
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

## DEF-021: input no llega al FPS en Xorg real con WM

- Módulo: grender3d / ginput_x11 / integración del FPS
- Severidad: bloqueante para la jugabilidad
- Estado: **RESUELTO EN MOTOR; VALIDACIÓN EN XORG REAL PENDIENTE**
- Repro mínimo: ejecutar el FPS en Xorg real con WM y probar mouse, click y
  WASD. El síntoma observado fue ausencia de rotación, disparo y movimiento.
- Auditoría del caller:
  * Antes del cambio no había `XSetInputFocus` ni `XMapRaised` en `main.c`;
    `grender3d` ya ejecutaba `XMapWindow` en `modules/grender3d/grender3d.c:217`.
  * El setup inicial se complementó con `fps_focus_window` para diferir el foco
    hasta `IsViewable`; véase DEF-023.
  * `ginput_x11_poll_warp` se llama en `main.c:331`; WASD se lee en
    `main.c:348-351`; mouse delta en `main.c:338-343`; click izquierdo se lee
    con botón X11 `1` en `main.c:358`, correctamente según
    `ginput_x11.h:52`.
  * yaw/pitch sí se aplican a `fps_forward` y a `GM_Mat4LookAt`; no hay un bug
    de view matrix en el caller.
- Causa raíz confirmada por auditoría:
  * `modules/grender3d/grender3d.c:323-337`: `gr_x11_pump` ejecuta
    `while (XPending) XNextEvent` y descarta todos los eventos que no son
    `ClientMessage`/`DestroyNotify`.
  * `modules/grender3d/grender3d.c:566-574`: `grender3d_end_frame` llama a
    `gr_x11_pump` después de `glXSwapBuffers`.
  * El loop del FPS polling en `main.c:599` y renderiza en `main.c:605`; por
    tanto, los eventos de entrada quedan consumidos por el renderer antes del
    siguiente poll de `ginput_x11`. Esto explica la pérdida de teclas, botones
    y movimiento, incluso con foco correcto.
- Defecto adicional en el adapter:
  * `ginput_x11.c:96-140` sí hace el loop `XPending`/`XNextEvent` y procesa
    KeyPress, KeyRelease, MotionNotify, ButtonPress y ButtonRelease.
  * `ginput_x11.c:54-58` suscribe los masks de teclado, botones y movimiento.
  * `ginput_x11.c:177-180`: el `XGrabPointer` solo solicita
    `PointerMotionMask | ButtonPressMask | ButtonReleaseMask`; las teclas
    dependen de `XSelectInput` y del foco.
  * `ginput_x11.c:194-207`: `ginput_x11_poll_warp` pone `has_last_pos=0` después
    de cada warp. El primer `MotionNotify` posterior se descarta en
    `ginput_x11.c:114-120`, por lo que también puede perder deltas reales.
- Resolución aplicada:
  * `modules/grender3d/grender3d.c:323-334`: `gr_x11_pump` usa
    `XCheckTypedWindowEvent` para consumir solo `ClientMessage` y
    `DestroyNotify`; los eventos de teclado, botones y movimiento quedan en la
    cola para `ginput_x11`.
  * `modules/ginput/src/ginput_x11.c:200-229`: con grab, `poll_warp` ignora los
    `MotionNotify` durante el poll y muestrea la posición con `XQueryPointer`.
    El warp recentra el puntero sin contaminar el delta; grab/ungrab reinician
    la base de posición.
  * Se mantiene el setup de foco y `--debug` de `main.c`.
- Evidencia posterior en Xvfb/llvmpipe:
  * XTEST del FPS: `W=1`, `L=1`, deltas `(50,30)` y `(100,60)`, con yaw/pitch
    cambiantes; el movimiento del jugador también cambió.
  * Harness temporal del puente: input preservado y `WM_DELETE` manejado: PASS.
  * Batería completa de FPS, gmesh, gphys3d, grender3d, demos, probes v1/v2 y
    ginput: exit 0; `demo_ginput_x11`: timeout 124 esperado.
- Pendiente: repetir `--debug --frames 300` en el Xorg real del usuario para
  confirmar el resultado con WM; no se afirma validación hardware desde el sandbox.

## DEF-022: la ventana maximizada no redimensionaba el contenido

- Módulo: grender3d / integración del FPS
- Severidad: degradante; no bloqueante para el MVP
- Estado: **RESUELTO EN CÓDIGO; VALIDACIÓN VISUAL EN XORG REAL PENDIENTE**
- Resolución Fase 1: `grender3d` consulta el tamaño actual de la ventana al
  iniciar `begin_frame` y pasa las dimensiones nuevas al swapchain; el FPS
  recalcula la projection con el aspect ratio actual mediante
  `grender3d_get_size`. Se añadió `grender3d_get_size` de forma aditiva.
- Evidencia sandbox (llvmpipe/Xvfb, no hardware real):
  * `make -C modules/grender3d -j1 X11ROOT=/workspace/x11root EGLROOT=/workspace/eglroot`: exit 0.
  * `make -C examples/demo_fps demo`: exit 0.
  * Harness temporal de resize: 320x240, 640x480 y 400x300; `resize: PASS`.
  * FPS `--once`: exit 0, pixel `RGBA(64,69,76,255)`.
  * Probe v1 `--once`: exit 0, pixel `RGBA(127,127,253,255)`.
  * Regresión completa: gmesh 210 checks, gphys3d, demos, probes y ginput
    exit 0; `demo_ginput_x11`: timeout 124 esperado.
- Pendiente: maximizar la ventana en el Xorg real del usuario y confirmar
  visualmente que el contenido se escala sin deformarse.

## DEF-023: XSetInputFocus prematuro causaba BadMatch al reabrir

- Módulo: integración del FPS
- Severidad: bloqueante al arrancar; **RESUELTO en el caller**
- Repro mínimo: cerrar y volver a abrir el FPS con WM; el log mostraba
  `X Error ... BadMatch`, opcode `42 (X_SetInputFocus)`.
- Causa: `XMapRaised` + `XSync` no garantizan que el WM haya hecho visible la
  ventana antes de solicitar el foco.
- Resolución: `fps_focus_window` comprueba `attr.map_state == IsViewable` antes
  de `XSetInputFocus`; si no está visible, `focus_pending` reintenta en
  `fps_input` y el grab se realiza después.
- Evidencia: tres arranques consecutivos en Xvfb terminaron con exit 0 y sin
  `BadMatch`; el log idle de `--debug` no contiene líneas `frame=`, `event=` ni
  kills periódicos.
- Pendiente: confirmar el segundo arranque en el Xorg real del usuario.

## DEF-024: texturas GLB bloqueadas por decoder y mapping de materiales

- Módulo: gmesh / grender3d / integración del FPS
- Severidad: bloqueante para la Fase 2 (UV/texturas)
- Estado: **BLOQUEANTE; NO SE APLICÓ CAMBIO DE CÓDIGO**
- Evidencia: `weapon_ak47.glb` contiene 2 imágenes PNG y 2 materiales;
  `props_barriles_cajas.glb` contiene 4 imágenes (PNG/JPEG) y 4 materiales.
  `GME_LoadGLB` concatena vertices e índices, pero `GMELodInfo` no conserva
  rangos por primitiva ni la asociación material→textura. Además, los módulos
  permitidos no exponen un decodificador PNG/JPEG listo para usar:
  `modules/textures` recibe bytes RGBA del host y `miniz` solo aporta
  descompresión, no decodificación de esas imágenes. El `LoadImage` de raylib
  no está permitido para este demo.
- Esperado: renderizar el AK y los props con sus texturas embebidas y con la
  asociación material→primitiva correcta.
- Real: se detuvo la Fase 2 antes de escribir código; no se usó una textura
  procedural como sustituto ni se vendorizó una dependencia nueva.
- Decisión: pendiente. Se requiere autorizar una dependencia/decodificador o
  proporcionar una vía de assets ya decodificada y definir cómo se preservan
  los materiales; mientras tanto no se ejecutan las Fases 3 y 4.

## Roadmap Fase 5 — skinning (no ejecutado)

- Requiere bone weights e bone indices en el vertex buffer.
- Requiere un shader con matrix palette y un bridge `ganim → grender3d`.
- Debe ejecutarse en una ronda posterior, solo cuando el usuario lo solicite
  explícitamente; no forma parte de este entrega.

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
| DEF-021 | RESUELTO en motor: pump selectivo + delta por XQueryPointer; HW pendiente |
| DEF-022 | RESUELTO EN CÓDIGO: resize de swapchain/projection; validación visual HW pendiente |
| DEF-023 | RESUELTO en caller: foco diferido hasta IsViewable; HW pendiente |
| DEF-024 | BLOQUEANTE Fase 2: decoder de imágenes y mapping material→primitiva |

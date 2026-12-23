# DESIGN.md — FPS integrador MVP

## 1. Decisión de arquitectura

Se usa **Opción A: arrays manuales**, sin `gworld` ni `gscene`. El MVP necesita
ocho targets y un jugador; una sincronización explícita de transforms es suficiente y
reduce la superficie de integración. `gworld` queda para una iteración ECS
posterior cuando este MVP funcione.

| Módulo | Uso |
|---|---|
| `grender3d` | Ventana/contexto GL 3.3, meshes pos+color/UV, texturas, instancing y matrices de dibujo |
| `gmesh` | Carga GLB completo, UV, rangos de materiales y texturas RGBA embebidas |
| `gphys3d` | Mundo Jolt, cuerpo dinámico del jugador, suelo, targets estáticos, velocity, impulse y raycast |
| `ginput_x11` | WASD, Space, click, ESC y mouse-look con grab+warp |
| `gmath` | Vectores, view/projection, matrices model y inverse(view) |
| X11 | Display/Window compartidos entre `grender3d` y `ginput_x11` |

## 2. Loop de juego

1. **INPUT**: `ginput_x11_poll_warp`; leer WASD, Space, click, ESC y deltas de
   mouse. Detectar flancos de Space/click para no repetir acciones mantenidas.
2. **FÍSICA**: conservar la componente Y de la velocity, aplicar la velocity
   horizontal deseada, aplicar impulse de salto si se pulsó Space y ejecutar
   `gphys3d_world_step(1/60)`; la gravedad la proporciona Jolt. El impulse se
   escala empíricamente a 3200 porque la API no expone la masa efectiva; Space
   no consulta `grounded` porque esa API tampoco existe (DEF-020).
3. **SYNC**: leer la posición/rotación del jugador y de los targets con
   `gphys3d_body_get_transform`.
4. **RENDER**: componer view/proj con gmath, dibujar suelo, targets y viewmodel;
   los assets UV se dibujan por rangos de material con texturas y tint; después
   escribir kills en stdout cuando corresponda.

## 3. Nivel y targets

- Suelo físico: box de medios `(50, 0.5, 50)` en `(0,-1,0)`, equivalente a
  100x1x100; su superficie superior está en `y=-0.5`.
- Suelo render: quad del mismo tamaño y altura, creado por el caller.
- Jugador: caja dinámica alta de medios `(0.3,0.9,0.3)`, masa 1, inicial en
  `(0,2,8)`; la cámara usa su transform más un offset vertical de `1.1 m`,
  situado por encima de la caja de colisión para evitar autoimpactos del raycast.
  Se elige esta forma porque la cápsula dinámica de `gphys3d` se vuelca al
  aplicar velocity horizontal (DEF-019).
- Ocho targets estáticos en grid 2x4, espaciado 4 m: columnas x = `-6,-2,2,6`
  y filas z = `-4,-8`. Cada body es una caja estática de medios
  `(0.45,0.55,0.45)`; el ID del host y la comparación de puntero con
  `raycast.body` distinguen targets del suelo.
- Estado `VIVO`/`MUERTO`: al recibir un hit, el target pasa a MUERTO y su tint
  cambia de rojo a gris. No hay respawn en este MVP.
- Se usa un único mesh base de props. Con UV se dibujan sus rangos de material
  individualmente con tint por target; sin UV se conserva el path instanciado
  y el color por instancia.

## 4. Limitación de assets y orientación

DEF-013 ya carga todos los meshes, pero el merge **no aplica transforms de nodo
o del grafo de escena**. `props_barriles_cajas.glb` contiene cuatro meshes
(barril, caja, crate y barril de combustible); por tanto cada instancia del MVP
es el mesh completo de props en coordenadas locales, no necesariamente ocho
barriles aislados ni la disposición original de la escena. El caller aplica solo
una normalización fija de centro/orientación para hacer visible el asset; esta
limitación se registra como DEF-018.

La Fase 2 añade UV y texturas embebidas con stb_image. gmesh conserva los
rangos material→primitiva y el FPS crea una textura GPU por imagen; los
materiales sin textura usan el fallback de color. No se aplican transforms de
nodo ni se inventan texturas procedural.

## 5. Cámara y arma

- Yaw alrededor de Y y pitch alrededor de X local; pitch clamped a ±89°.
- View con `GM_Mat4LookAt`; projection con `GM_Mat4Persp` (60° vertical).
- Forward inicial hacia `-Z`; WASD usa forward/right horizontal y normaliza la
  dirección para no acelerar en diagonal.
- `weapon_ak47.glb` se dibuja como viewmodel con la misma projection. El model
  usa `inverse(view) * translate(0.2,-0.2,-0.5) * scale(0.1)`, con centrado y
  rotación fija adicionales para compensar las coordenadas locales del GLB.
- No hay viewmodel con FOV separado; el arma puede clipear contra geometría
  cercana (DEF-017).

## 6. Disparo y HUD

- Click izquierdo: raycast desde la posición de ojo de cámara en la dirección
  de vista, distancia máxima 100. Si `hit.body` coincide con un target VIVO,
  se marca MUERTO, se actualiza su color y se incrementa `kills`. Como la API
  no filtra bodies, el caller avanza el origen en pasos de 1 cm si el ray impacta
  al propio jugador.
- `grender3d` no expone debug lines ni pipeline 2D: crosshair **SKIP** y DEF-016.
- HUD textual está bloqueado por DEF-015; kills se imprime como `kills=N` por
  stdout cada 60 frames en modo normal y al registrar una muerte. Con `--debug`,
  los kills periódicos se suprimen para no llenar el log de eventos.

## 7. Criterios de éxito

- `make -C examples/demo_fps demo` compila sin raylib y genera un binario <1 MB.
- En X11 la ventana permanece abierta hasta ESC/cierre; en headless `--frames N`
  permite pruebas acotadas.
- WASD modifica la velocity horizontal y Jolt mueve la caja del jugador; Space aplica
  impulse vertical; mouse-look cambia yaw/pitch.
- Un raycast contra un target VIVO lo marca MUERTO y cambia su color a gris.
- ESC/cierre de ventana ejecutan cleanup de input, meshes, render, física y gmesh.
- No se implementan skinning, iluminación real, HUD textual renderizado,
  recarga, ADS, sprint, crouch, recoil, sonido, IA ni multijugador.

### Verificación

- `make -C examples/demo_fps demo`: exit 0; binario de 545.520 bytes (<1 MB).
- `make -C modules/gmesh test`: 210 checks + test de texturas; `make -C
  modules/grender3d run_test`: pipeline original y quad texturizado, exit 0.
- `--once`: exit 0; `--headless --frames 180`: exit 0; `--frames 100` con X11:
  exit 0.
- `--once --debug`, `FPS_DEBUG=1 --once` y windowed `--debug --frames 5`:
  exit 0; en Xvfb el log inicial muestra `focus == window`.
- Una ejecución windowed con `--frames 1000000` permaneció activa hasta el
  timeout externo (exit 124), sin abortos.
- Las pruebas de movimiento, salto, raycast y cambio de color se verificaron con
  un harness temporal fuera del repo; no se añadió como dependencia.
- No se afirma validación visual ni de interacción en el hardware Void real desde
  este sandbox llvmpipe.

## 8. Diagnóstico de input en Xorg real

`--debug` (o `FPS_DEBUG=1`) escribe en stderr solo cuando cambia el estado de
teclas o botones, o cuando hay movimiento del mouse. Cada línea comienza con
`event=key`, `event=button` o `event=mouse` e incluye deltas, posición, yaw,
pitch y kills. No hay líneas por frame ni kills periódicos en modo debug.

El caller usa `fps_focus_window`: comprueba `IsViewable` antes de ejecutar
`XSetInputFocus`, `XSync` y el grab, y reintenta en los frames siguientes si el
WM todavía no ha mapeado la ventana. Esto evita el `BadMatch` del segundo
arranque. Si el foco se aplica, el log inicial incluye `debug: focus=...`.
DEF-021 también corrigió el consumo de eventos del renderer y el delta del warp.

Protocolo en el Void Linux del usuario:

```bash
make -C examples/demo_fps demo
DISPLAY=:1 ./examples/demo_fps/build/demo_fps --debug --frames 300 \
  > /tmp/fps_debug.log 2>&1
# Mientras corre: mover mouse, presionar WASD y hacer click izquierdo.
cat /tmp/fps_debug.log
```

- Si no aparecen teclas/botones/deltas, el problema está antes o durante la
  entrega de eventos X11.
- Si llegan eventos pero no cambian yaw/pitch o `player_pos`, hay que revisar la
  aplicación del input y la física.
- Si el log muestra deltas siempre en `(0,0)` con grab activo, revisar la entrega
  de eventos y el muestreo de warp de `ginput_x11_poll_warp` (DEF-021).

La causa principal fue identificada en `grender3d_end_frame` → `gr_x11_pump`: el
renderer consumía los eventos en el mismo `Display`. Ahora el pump consume solo
eventos de cierre y `ginput_x11_poll_warp` usa `XQueryPointer` para medir el
movimiento real. La prueba XTEST en Xvfb registró teclas, botones y deltas
nonzero, y el log posterior contiene únicamente eventos de acción; la validación
con WM real sigue pendiente.

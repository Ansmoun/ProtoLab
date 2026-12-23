# DESIGN.md — FPS integrador mínimo

> **ESTADO: PLAN BLOQUEADO ANTES DE ESCRIBIR CÓDIGO.**
> `weapon_ak47.glb` no se carga completo con la API actual de gmesh
> (DEF-013). No se escribió un `main.c` nuevo ni un Makefile nuevo y no se
> modificó el demo raylib anterior. La implementación se detiene hasta
> resolver el defecto del loader o aprobar otro viewmodel.

## 1. Módulos y uso previsto

| Módulo | Uso previsto | Limitación comprobada |
|---|---|---|
| `grender3d` | Renderizado 3D de meshes, matrices view/proj manuales y dibujado del nivel, targets y arma | No tiene pipeline 2D, líneas de debug ni texto; el código llamador compone view/proj |
| `gmesh` | Carga `weapon_ak47.glb` y `props_barriles_cajas.glb`, con adaptación pos+color | `GME_LoadGLB` lee solamente `meshes[0]`; el AK devuelve una fracción del modelo (DEF-013) |
| `gphys3d` | Mundo físico, cajas estáticas del nivel, `world_step` y raycasts de colisión | No expone API de velocidad, impulso ni `set_transform`; el raycast devuelve `body=NULL` (DEF-014) |
| `ginput_x11` | WASD, Ctrl, Shift, Space, click izquierdo, ESC y mouse-look con grab+warp | API raw; el código llamador debe detectar las transiciones de click y salto |
| `gscene` | Transformaciones de targets y matrices mundiales si se usa el scene graph | Su API de rotación es limitada para una cámara FPS; cámara/arma pueden usar gmath manual |
| `gworld` | ECS de jugador y targets, componentes Transform y sincronización explícita del código llamador | La API real es global `GW_Init`/`GW_Spawn`, no existe `GW_World*`; DEF-010 requiere sincronización del código llamador |
| `gmath` | Vectores, matrices view/proj/model, AABB y `GM_RayAABB` para identificar targets | No resuelve por sí solo la falta de bodyID en gphys3d |

### Exclusiones de esta versión

- Enemigos animados/skinning: DEF-006.
- Iluminación real y normales en shader: DEF-007.
- HUD/texto con `gui`: DEF-008.
- Multijugador, IA, granadas, recarga, ADS, sonido, audio procedural y
  cualquier funcionalidad fuera de la lista del encargo.
- No se toca `modules/` ni `examples/demo_fps_probe/`.

## 2. Loop de juego previsto (4 fases)

1. **FASE 1 INPUT**: `ginput_x11_poll_warp`, lectura de WASD/Ctrl/Shift/Space,
   delta de mouse y transición de click izquierdo; ESC y `should_quit` detienen
   el loop.
2. **FASE 2 FÍSICA**: aplicar las intenciones de movimiento al estado
   cinemático del jugador, `gphys3d_world_step(phys, 1/60)` y raycasts contra
   el nivel. Mientras no exista API de velocity/set_transform, se documenta la
   aproximación de teletransporte incremental con colisión por raycast
   (DEF-014), no física de cuerpo rígido real de la cápsula.
3. **FASE 3 SYNC**: `gphys3d_body_get_transform` para los cuerpos que sí se
   utilizan y escritura explícita del código llamador en componentes Transform de
   `gworld` (DEF-010). No se inventa un `GW_World*`: la API real es global.
4. **FASE 4 RENDER**: `grender3d_begin_frame`, dibujado del nivel, targets y
   viewmodel con view/proj/model de gmath y `grender3d_end_frame`.

## 3. Layout del nivel previsto

- Suelo estático: caja de medios `(50, 0.5, 50)`, centro `(0,-0.5,0)`,
  equivalente a un plano de 100x100 con superficie superior en `y=0`.
- Cuatro paredes perimetrales estáticas, altura 2 y espesor 0.5, en los
  límites de la arena de 100x100.
- Ocho barriles del GLB `props_barriles_cajas.glb` como targets/cobertura en
  posiciones fijas. Las coordenadas exactas y la orientación/escala del asset
  se validarán al desbloquear la carga; no se inventará un sustituto visual.

## 4. Arma y disparo previstos

- Modelo: `weapon_ak47.glb`, viewmodel fijo en la esquina inferior derecha,
  relativo a la cámara, sin bobbing.
- **Bloqueo actual**: el GLB contiene 16 meshes y 668 vértices, pero
  `GME_LoadGLB` devuelve solamente `meshes[0]`: 60 vértices y 90 índices
  (DEF-013). No se usará un cubo ni otro asset como sustituto sin aprobación.
- Disparo previsto: raycast desde la posición de cámara en dirección de vista,
  `max_dist=100`. Como `gphys3d_raycast` no devuelve el body (DEF-014), la
  identificación del target se haría con AABB de gmath y la distancia del
  raycast del nivel, no con una etiqueta inventada.

## 5. Targets previstos

- Ocho barriles estáticos con estado `VIVO`/`MUERTO`.
- Al recibir hit: color rojo → gris y contabilizar una baja.
- Respawn habilitado tras 3 segundos; al revivir, color rojo otra vez.
- Los cuerpos estáticos se crean en gphys3d para colisión/raycast, pero la
  identificación visual se hará por AABB del código llamador mientras dure DEF-014.

## 6. HUD previsto y limitación

- `grender3d` no expone pipeline 2D, líneas de debug ni rasterización de texto.
- Se omite el crosshair en esta versión y se documenta DEF-015.
- Las bajas se imprimirán como `kills=N` por stdout cada 60 frames, como
  alternativa permitida por el encargo; no se implementará texto con `gui`
  (DEF-008).

## 7. Criterios de éxito previstos

- `make -C examples/demo_fps demo` termina con exit 0.
- Con `DISPLAY=:1`, la ventana permanece abierta hasta ESC.
- WASD mueve el jugador; suelo y paredes detienen el movimiento.
- Mouse rota yaw+pitch con grab+warp.
- Click izquierdo ejecuta hitscan; targets cambian de color.
- Las bajas aparecen en stdout cada 60 frames.
- No se implementan enemigos animados, iluminación real ni HUD con gui.

### Estado de verificación

No hay build, run, log de 5 segundos ni observación visual del nuevo
integrador: la implementación se detuvo antes de escribir código por DEF-013.
Los archivos `main.c` y `Makefile` previos de `examples/demo_fps` permanecen
intactos.

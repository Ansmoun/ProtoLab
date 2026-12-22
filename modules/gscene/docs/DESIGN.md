# gscene — DISEÑO (puerta 2)

## Modelo y contratos

`gscene` es un grafo de nodos 2D/3D con transforms locales y mundiales,
dos relojes lógicos, caché de render invalidable, tracks de animación,
focus/eventos, gestos, transiciones, snapshot, predicción de assets y
quads de UI deformables con proyección de cámara perspectiva.
El host posee `GSCWorld`; `GSC_Init` hace `memset` y fija Capacidades,
nunca allocate ni libera memoria. No hay malloc en ningún camino.

### Nodos y transforms

- IDs de 32 bits: índice+1 en los 16 bits bajos y generación en los 16
  altos. El índice 0 del ID está reservado a inválido. Al reutilizar un
  slot la generación avanza; un ID viejo nunca valida el slot nuevo.
- Padres deben existir al crear el hijo. No hay reparent en v0.1.
  `GSC_Resolve` resuelve recursivamente con marcas de visita, detecta
  ciclos y deja padres antes que hijos.
- `GSCTransform` = posición vec3 + quaternion + escala vec3. En 2D z=0,
  rotación Z y escala z=1. La matriz local es T·R·S; la mundial es
  padre·local. `world_matrix` e `inverse_world` son autoritativas.
- Todo nodo se crea con `GSC_NODE_VISIBLE`; `GSC_NODE_FOCUSABLE`, `CLIPPING`
  y `DRAGGABLE` son bits opcionales. Se oculta con `GSC_SetVisible(false)`.
  Visibilidad efectiva exige Visible en todos los ancestros.
- Nombres opcionales, únicos y ≤31 bytes. `order` monotonically creciente
  desempata z-order en picking y focus.
- Límites: 256 nodos, 128 tracks, 8 keys/track, 512 entradas de caché,
  256 redraws, 8 transiciones, 16 strokes de gesto, 128 assets de predicción.
  Capacidades configurables hasta esos techos; desbordes = `GSC_ERR_FULL`.

### Dos relojes y caché

- `GSC_Tick(w, dtShown, dtAnim)` avanza `st` y `at` por separado. dt
  negativo, NaN o infinito se ignora. `dtShown` mueve transiciones y
  redraw; `dtAnim` mueve tracks.
- `GSC_ShowNode(id,st,at)` fija las bases del nodo. En `GSC_Render`, el
  tiempo local es `st - st_base + st_offset`; si el reloj externo retrocede,
  el offset se corrige para no retroceder el tiempo local.
- La clave de caché es node+generación+revisión+versión de asset+
  dimensiones+ bases de tiempo. Una revisión cambia al mutar transform,
  visibilidad, alpha, asset o invalidar. El entry devuelve `GSCRRender`
  con matriz mundial, tiempos locales y serial; no contiene píxeles.
- `GSC_Invalidate` y `GSC_InvalidateAsset` invalidan el subárbol y encolan
  redraw. `GSC_PopRedraw` devuelve los redraw debidos por orden `(when,slot)`.
- Caché llena: se reutiliza la entrada invalid o round-robin; evictions son
  observables en stats.

### Tracks ATL-like

- `GSCKey{time,value[4],interp}`; los tiempos son estrictamente crecientes,
  el primero ≥0 y la duración es el tiempo de la última key. Se admiten
  keys escalares, vec3 (`POS`, `SCALE`) y quaternion. `interp` del key final
  gobierna el segmento que termina en él.
- Propiedades: POS_X/Y/Z, POS vec3, ROT quaternion, SCALE_X/Y/Z, SCALE vec3,
  ALPHA y VISIBLE. Interpolación linear, STEP, smoothstep, ease-in/out/in-out.
  ROT usa `GM_QuatSlerp` con normalización; VISIBLE es step por valor ≥0.5.
- `repeats=-1` bucle infinito; `repeats=0` una vez; `n>0` n repeticiones
  extra. Con dt grande se calcula el ciclo matemáticamente, sin bucle de
  iteraciones por repetición.
- `replace` detiene tracks activos del mismo nodo/propiedad.
  `from_current` prepend una key en t=0 con el valor actual; si ya hay key
  en t=0 se sustituye su valor. Sin `replace`, `from_current` es ARG.
  `replace` y `GSC_StopTrack` liberan los slots para reutilización; los IDs
  viejos quedan invalidados al reutilizar el slot.
- `GSC_SeekTrack` evalúa inmediatamente; en track finito, seek al final lo
  termina. `GSC_TrackValue` evalúa el estado actual sin mutar la escena.

### Fokus, eventos y gestos

- `GSC_Pick2D` transforma el punto por la inversa mundial y prueba el rect
  local; gana mayor zorder y luego mayor `order`. `GSC_PickRay` intersecta
  el plano local z=0 (o rect 2D) y elige la menor distancia mundial.
- `GSC_SendEvent` transformed coordenadas a cada nodo y propaga hacia los
  padres si el callback devuelve false. `GSC_Pointer` genera down/up y
  activate si down y up ocurren en el mismo nodo; focus se cambia al down.
- Focus requiere nodo focusable y cadena visible. `FocusOrdered` usa orden
  de declaración; `FocusNearest` usa dirección, dot>0 y distancia
  perpendicular normalizada, con desempate por order.
- Gestos cuantizan ángulo a 8 direcciones con umbrales de componente y
  stroke en píxeles; result tiene hasta 16 strokes y descarte contable.

### Transiciones

- Types DISSOLVE, FADE y MASK. old_root/new_root deben existir; MASK requiere
  control válido. `duration>0`. `GSC_Tick(dtShown)` avanza elapsed y al
  llegar al final marca inactive pero conserva el sample final.
- Sample: progress = warp(elapsed/duration), old_weight=1-progress,
  new_weight=progress, events_enabled cuando elapsed>=duration.
  MASK usa alpha del control (reverse invierte). El backend combina los
  dos `GSCRRender` devueltos por `GSC_TransitionRender(width,height)`.
- No hay cadena automática de transiciones ni render targets GPU.

### Snapshot/restore

Formato little-endian explicite, sin padding de structs:

- Header 64 bytes: magic `GSCS`, version u16=1, header_size u16=64,
  node_count u32, track_count u32, transition_count u32, focus u32,
  hover u32, pressed u32, st f64, at f64, pointer_x f32, pointer_y f32,
  pointer_was_down u32, crc32 u32.
- Node record 188 bytes: slot, generation, parent, flags, zorder,
  pos[3], rot[4], scale[3], bounds[4], alpha, asset_id, asset_version,
  order u64, st_base, at_base, st_offset, at_offset, last_st, last_at,
  has_render_time, dirty, revision, name[32].
- Track record 280 bytes: slot, generation, node, property, key_count,
  8 keys (time f64 + value[4] f32 + interp u32), duration, elapsed,
  repeats i32, time_scale, active u32, paused u32.
- Transition record 56 bytes: slot, generation, old, new, control, type,
  duration, elapsed, warp, reverse, active, used.
- CRC32 IEEE sobre el payload de records. Restore valida magic, versión,
  longitud, capacidades, CRC y que los slots/generaciones actuales
  coincidan; se aplica a una copia de trabajo y se publica solo si todo el
  restore y `GSC_Resolve` terminan correctamente, sin cambios parciales.
  Callbacks y userdata se conservan del mundo actual. Stats de caché se
  reinician y se invalidan todos los entries. `next_order` se reconstruye
  como max(order)+1; el historial de nodos destruidos no se serializa.

### Predicción

`GSC_Predict` recorre nodos visibles en order, deduplica asset_id nonzero y
llama `GSCPredictFn(asset_id,userdata)` en ese orden. Si supera 128 assets,
cuenta drops y se detiene. El host conecta el callback a `gassets` o
`gstream`; el núcleo no abre archivos ni crea hilos.

## UI quad 3D y cámara (extensión U-9)

- `GSCUiQuad` es propiedad del host y describe una malla regular en el plano
  local XY. `segments` admite 1..4; hay `(segments+1)^2` vértices (máximo 25)
  y `2*segments^2` triángulos (máximo 32). La inicialización crea un cuadrado
  con z=0; `GSCUiQuadSetVertex` permite moldear x/y/z sin allocation.
  `GSCUiQuadSpawn` crea el nodo y el quad en una llamada, usando `def->bounds`,
  y destruye el nodo si la inicialización falla.
- El `GSCNodeId` del quad referencia un nodo de `GSCWorld`. Su TRS local y
  jerárquico inclina, gira, escala y desplaza toda la malla; los vértices
  deforman únicamente la geometría local. No hay reparent ni malloc.
- `GSCUiQuadTriangle` publica los índices estables de cada celda: dos
  triángulos CCW en el plano local. El backend decide culling y clipping.
- `GSCUiCamera` contiene eye/target/up, FOV vertical, aspect, near y far.
  La proyección usa las APIs públicas `GM_Mat4LookAt` y `GM_Mat4Persp`.
  `GSCUiQuadProject` entrega clip, NDC, pantalla (y descendente), depth=clip.w
  y `in_frustum` para cada vértice; el caller reserva
  `GSCUiQuadVertexCount(quad)` entradas. No recorta triángulos contra near: el
  backend usa `clip` para hacerlo; la demo mantiene vértices dentro del
  frustum y marca los demás como fuera.
- Los quads y sus vértices son definiciones del host, no estado serializado
  por el snapshot v1. El snapshot sí conserva el nodo, su TRS y su jerarquía;
  el host serializa las definiciones de UI si necesita persistirlas.
- La demo visual usa dos viewports con el mismo cuadrado: referencia plana y
  menú inclinado/rotado/deformado. Un rasterizador C99 propio pinta los
  triángulos proyectados y escribe PNG stored; no necesita raylib/X11.

## Errores

`GSC_OK=0`, `ARG=-1` (argumento, ID, tiempo o definición inválida),
`FULL=-2` (pool/agota capacidad), `NOT_FOUND=-3` (ID o asset ausente),
`STATE=-4` (estado incompatible), `CORRUPT=-5` (snapshot inválido).
`GSC_GetError` devuelve el último error; las funciones de consulta no
propagan errores por excepciones.

## Qué NO hace

No dibuja, no carga TTF/assets/disco, no reproduce audio, no serializa
callbacks, no hace rollback de red ni crea hilos. Esas capacidades se
componen por APIs públicas de los módulos correspondientes.

## Verificación realizada

`make test` ejecuta 284 checks con transforms 2D/3D, jerarquía, IDs y
generaciones, matrices inversas, caché e invalidación, dos relojes, tracks
escalares/vec3/quaternion/easing/repeats/interrupción, picking 2D/ray, focus,
eventos, gestos, transiciones, snapshot/restore, predicción, quads UI,
proyección perspectiva, límites y fuzz determinista de 10.000 casos. Los
goldens `gscene_snapshot.bin` y `gscene_ui_projection.bin` se comparan byte a
byte. `make demo` ejecuta el demo headless autocontenido.

`make shot` ejecuta dos renders idénticos, escribe `../../../examples/gscene/captura_final.png` y
pasa el oráculo de píxeles 13/13: cuadrado plano, menú inclinado/deformado,
perspectiva, shading y vértices visibles. `make asan` repite la suite y la
demo visual con ASan/UBSan sin errores, incluida la captura y su oráculo.

Medición nativa del presupuesto el 2026-12-22: 200 frames con 32 nodos en
0.36–0.40 ms (CPU, sin render GPU), límite duro de 100 ms. La evidencia completa
está en `../../../test/gscene/ultima_corrida.log`. Para MADURO todavía falta la auditoría
entre pares y la lectura primaria de las referencias UI marcadas en
`REFERENCIAS.md`; la demo visual ya existe.

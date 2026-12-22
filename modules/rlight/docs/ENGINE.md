# ENGINE.md — qué es la luz en rlight

Documento de diseño de rlight v0.4. Responde la pregunta central: **¿de dónde
se produce la luz y qué es la luz en el código?**

## 1. La luz es un componente con estado (`RLLight`)

Una luz NO es una llamada de dibujo: es una **entidad viva** (`src/rlight_core.h`)
con tipo, forma, animación y dueño:

| Campo | Qué es | Técnica retro de origen |
|---|---|---|
| `type` | `RL_LIGHT_POINT` o `RL_LIGHT_SPOT` (dir + apertura) | antorcha de Doom (spot cónico) |
| `intensity` | intensidad base 0..1 | nivel de paleta de Ultima Underworld |
| `style` + `styleFps` | **light style de Quake**: string `"mmamam..."` donde `a`=apagada, `z`=máximo; avanza a N pasos/segundo | Quake (Carmack 1996): animar luces sin coste, por tabla |
| `flicker` | parpadeo analógico por senos (alternativa al style) | antorchas de Diablo |
| `fading` + `fadeTo/fadeDur` | animación de intensidad: subir/bajar, fade-in/out | lamparas que se encienden/apagan |
| `owner` | metadata del emisor al que pertenece | la luz nace de un objeto, no del vacío |
| `blocked` | ¿los oclusores proyectan su sombra? | Diablo: lava/objetos brillantes no proyectan |

Presets históricos listos para usar: `RL_STYLE_FLICKER`, `RL_STYLE_CANDLE`,
`RL_STYLE_FAST_STROBE`, `RL_STYLE_SLOW_STROBE`, `RL_STYLE_FLUORESCENTE`
(`RL_STYLE_FLUORESCENT`), `RL_STYLE_GENTLE_PULSE`, etc.

La intensidad **efectiva** de cada luz cada frame es una sola función pura:

```
RLC_Effective(luz, t) = base (o fade en curso) × estilo de Quake (o flicker)
```

## 2. La luz vive en un CAMPO, no en la pantalla

El núcleo propaga cada luz sobre una **rejilla** (`RLGrid`) de niveles 0..255
por celda — el lightmap por tile de Ultima Underworld / Diablo:

- `RLC_Splat` estampa una luz en la rejilla (máximo por celda, no suma:
  nunca se "quema").
- El color acumulado por celda da el tinte (brillo aditivo retro).
- `RLC_Quantize(n)` reduce el campo a `n` escalones: la firma visual de la era
  de 256 colores, y de paso comprime el rango dinámico.

La misma rejilla y el mismo splat sirven para 2D (celdas = píxeles escalados)
y 3D (celdas = huella XZ del suelo). **El núcleo es único; 2D y 3D son
componentes delgados encima.**

## 3. La luz se BLOQUEA: oclusores y sombras

- `RL2D_CarveOccluder(rect)` / `RL3D_CarveColumn(x,z,w,d)` marcan celdas
  bloqueadas (muros, columnas).
- Al splattear, un **raycast LOS** desde el centro de la luz marca qué celdas
  ve; el rayo muere al tocar un oclusor (que sí recibe luz en su cara).
  Dilatación de 1 celda para evitar huecos entre rayos. Coste: O(rayos × pasos),
  con rayos limitados a 96.
- `RL2D_SetBlocked(id, false)` → la luz atraviesa todo (lava, objetos
  brillantes a nivel de suelo).
- `RLLight.selfR` (radio del emisor en unidades de mundo) → los rayos propios
  no mueren dentro de su emisor: un brasero no se hace sombra a sí mismo,
  pero sí proyecta sombra sobre las luces vecinas.
- **Densidad de rayos proporcional al radio**: el número de rayos es
  `arco · r · 1.5` (sin tope bajo) → separación ≤ 2/3 de celda a TODOS los
  radios (rays ∝ r) → cada celda del disco es cruzada por algún rayo: el halo
  cierra completo **sin dilatación**. Coste O(r²), el mismo que tocar el disco.
- **Sombra absoluta + penumbra**: los rayos NO se dilatan (la dilatación
  colaba 1 celda de luz dentro de la sombra: sombras grises, nunca negras).
  El borde se suaviza después con una **penumbra 3×3** (`visB`, rampa de 1
  celda que multiplica el splat) — borde suave como la luz, núcleo de sombra
  a 0 exacto. Sin filtros: la penumbra se calcula, no se filtra.
- Una luz **SPOT** además recorta su cono (apertura en radianes).

Resultado: **sombras reales** detrás de columnas en 2D (velo opaco) y en 3D
(charco cortado en el suelo).

## 4. Los emisores son geometría que se dibuja ENCIMA de la oscuridad

El orden por frame es la clave del look (técnica de los juegos de 16-bit):

**2D:**
```
dibujar escena            -> columnas, suelos, braseros APAGADOS
RL2D_ApplyDarkness()      -> velo de oscuridad con sombras recortadas
dibujar EMISORES          -> lava, llamas, neon: se ven auto-iluminados
RL2D_ApplyGlows()         -> brillo aditivo de color por cada luz
```

**3D:**
```
BeginMode3D:
    escena
    RL3D_ApplyFloor()     -> charcos aditivos con sombras y estela (gain 2.0
                             para atravesar el velo)
    RL3D_ApplyGlows(cam)  -> billboard aditivo en cada luz (presencia)
EndMode3D
RL3D_ApplyVeil()          -> velo de oscuridad en pantalla
BeginMode3D:              -> 2a pasada: EMISORES encima del velo (el depth
    emisores                 buffer de la 1a pasadas sigue activo: las
EndMode3D                    oclusiones de la escena siguen valiendo)
```

Así la lava brilla a pleno color en una sala a oscuras — exactamente como
el fuego de los braseros en los CRPG.

## 4b. Acabado del lightmap

La rejilla se escala a pantalla con **filtro bilinear** (`RL2D/3D_SetSmooth`,
defecto activado): la luz y las sombras comparten el mismo acabado suave y
volumétrico — el lightmap de baja resolución de Diablo, no bloques. Con
`SetSmooth(false)` vuelve al escalonado retro de bloques.

## 5. La luz deja estela

`RLC_Frame` decae la rejilla del frame anterior en vez de limpiarla
(`SetTrail(0.85..0.9)`): persistencia tipo fósforo de CRT. Al mover una luz,
su rastro se desvanece solo; una luz quieta mantiene su caída exacta porque
el splat es de máximo por celda. Coste: un escalar por celda.

## 5b. Sombras proyectadas planares (3D, Blinn 1988)

La técnica de época (PS2/Xbox/GC): proyectar la **silueta** del oclusor desde
la luz al plano del suelo. Doom, Baldur's Gate y los primeros 3D la usaron
porque cuesta casi nada y da sombras con la FORMA REAL del objeto, no manchas.

En rlight las sombras se **hornean en el lightmap por CPU**: la silueta se
rasteriza como factor multiplicativo en la rejilla (`shadowF`, relleno de
polígonos punto-en-hull), y el charco se empaqueta ya con la sombra dentro.
La sombra viaja DENTRO de la misma textura que la luz — cero rutas nuevas de
GPU, resultado idéntico en cualquier driver (decals horneados, como PS2).

**Sombras POR LUZ (v0.6.1):** el factor de sombra se rasteriza y aplica POR
LUZ (el splat de cada luz multiplica SU propio shadowF). Consecuencia: la
sombra de una luz solo apaga a ESA luz — con una farola roja y una azul, la
sombra que proyecta la roja queda iluminada por la azul (sombra azul) y donde
los dos charcos se cruzan la suma aditiva da violeta. Es el mismo resultado
que los shadow maps por luz de un motor moderno, al precio de un memset por
luz (la unión de sombras de la v0.6 oscurecía todas las luces juntas).

- Caja → sus 8 esquinas se proyectan al suelo (`k = l.y/(l.y-p.y)`), hull
  convexo 2D (monotone chain): cuñas nítidas que rotan con la luz.
- Esfera → el cono tangente luz-esfera corta el suelo en una elipse real
  (círculo de silueta de 24 muestras proyectado), no un círculo fingido.
- Penumbra barata: hull expandido max(6% del radio, 1.5 celdas) desde el
  centroide con factor más suave; núcleo con factor `(1-0.88*efectiva)`: luz
  fuerte = sombra dura, luz apagándose = sombra que se disuelve.
- Acabado: cobertura SUPERMUESTREADA 2×2 por celda (4 muestras punto-en-hull)
  -> rampa de borde de 4 pasos que el filtro bilinear del upscale termina de
  suavizar. El mismo acabado calculado que las sombras del 2D, sin filtros.
- Relleno por SCANLINE (la via retro clásica): hull convexo → una sola
  intersección arista-línea por fila; 2 líneas de muestreo por celda dan
  cobertura continua. O(filas × aristas + celdas cubiertas), no O(bbox × 4 ×
  aristas): aunque las cuñas se proyecten lejos, el coste no explota.
- `ApplyShadows` avanza los relojes de luz (tick del frame): la sombra usa la
  intensidad del MISMO frame (sin parpadeo fantasma durante flicker/strobe).
  El horneado por luz ocurre dentro de `ApplyFloor` (y `ApplyWalls`).
- API: `RL3D_ClearShadows/AddShadowBox/AddShadowSphere/AddShadowPoints/
  AddShadowModel/ApplyShadows(cam)` — llamar a `ApplyShadows` ANTES de
  `ApplyFloor` (misma frame). `AddShadowPoints` acepta los puntos que definen
  el volumen de CUALQUIER cuerpo (esquinas de cajas, cascarones); se copian.
  `AddShadowModel(Model, pos)` toma el AABB del mesh y lo coloca en 1 call.
- Límite honesto (como en PS2): la sombra del suelo vive en el plano y=0; no
  sube por caras verticales (las PAREDES tienen su propio pase, ver 5f).

## 5c. Bloom (el neón sangra en el material)

Godot/moderno en versión retro: dentro de la MISMA textura del charco (el
bug de rlsw con dobles `UpdateTexture` obliga a 1 subida por frame).

1. Umbral: celdas con `level > RL3D_BLOOM_THRESHOLD` aportan su color × exceso.
2. Blur box separable con ventana corredera, radio `RL3D_BLOOM_RADIUS` (2
   pasadas 1D en vez de un kernel 2D: O(n·R) en vez de O(n·R²)), SOLO sobre
   el bounding box del halo (el bloom vive junto a la luz).
3. Merge aditivo en el RGBA del pool antes de su única `UpdateTexture`: el
   halo de neón se derrama sobre el material circundante.

Coste: 2 buffers de bytes (gw×gh×3) + 3 pasadas lineales sobre la rejilla.

## 5d. Anclaje: la luz sigue a un cuerpo (`RL3D_Attach`)

La luz es un componente y puede MONTARSE en cualquier cuerpo del juego: le
pasas la dirección de memoria de su posición (`const Vector3 *tracked`) y un
offset local. Cada frame, antes de propagarse, el motor recoloca la luz en
`*tracked + offset`. El cuerpo ni sabe que la luz existe — el juego solo
actualiza su posición como siempre (una bala, un enemigo, el cursor).

- `RL3D_Attach(id, &posDelCuerpo, offset)` / `RL3D_Detach(id)`.
- El motor NUNCA escribe en `*tracked`: solo la lee.
- Coste: 3 sumas por luz anclada por frame.

## 5e. Luces estáticas horneadas (`RL3D_SetStatic` + `RL3D_BakeStatics`)

Antorchas de pared, farolas, cristales de lava: luces que NO cambian. Se
marcan con `RL3D_SetStatic(id, true)` y se hornean UNA vez con
`RL3D_BakeStatics()` (llamar tras crear la escena). Su aporte se copia a una
base horneada (suelo y paredes) y cada frame se fusiona con la parte dinámica
con un `max()` por celda. Las luces estáticas NO entran en el bucle dinámico:
coste por frame CERO, no importan cuántas sean.

- Horneado neutro: sin estilo ni flicker (lo horneado no parpadea); usa
  `RL_STYLE_NORMAL`. Si cambias una luz estática, vuelve a hornear.
- El APAGÓN demuestra el bake: las luces dinámicas se apagan y la esquina
  de la antorcha estática SIGUE iluminada.

## 5f. Paredes: luz vertical y sombras en muros (`RL3D_AddWall`)

El charco del suelo existe; las paredes eran ciegas. Una pared es un segmento
vertical (base A→B, altura h) con SU PROPIA mini-rejilla (u = largo, v = alto,
misma resolución de celda que el suelo) y su propia textura:

1. **Sombra proyectada al muro**: los mismos shapes se proyectan desde la luz
   al PLANO DE LA PARED (`k = sLuz/(sLuz-sPunto)`, proyección oblicua en vez
   de vertical) y se rasterizan con el MISMO relleno scanline generalizado.
   La elipse de la esfera orbitando sube y baja por el muro.
2. **Charco vertical**: misma matemática de caída que el suelo, distancia 3D
   luz→celda en el plano del muro. Solo se ilumina el lado de la normal
   (el interior de tu sala): pasa A→B de forma que la normal quede dentro.
3. **Estela y bloom compartidos**: la pared usa el mismo decay que el suelo
   (`SetTrail` se propaga) y el mismo empaquetado con ganancia.
4. Dibujo: 1 quad aditivo por pared, sin depth write (misma higiene v0.5.6),
   filtro bilinear. El quad se despega `RL3D_WALL_EPS` (0.25) hacia el lado
   iluminado por si la geometría del muro es gruesa (y `SetWallDepthTest`
   como plan B). PERO el bug que dejó los muros a oscuras durante varias
   versiones NO era el depth: era el ORDEN de `MatrixMultiply` en el xform
   del quad — en raylib 6 la aplicación es fila-vector (el último argumento
   se aplica primero), así que colocar es `MM(rx, MM(ry, t))`; el orden
   inverso mandaba los quads a un sitio equivocado de la sala (el "cuadrado
   que no encaja" reportado en v0.6) y los muros quedaban negros en
   CUALQUIER GPU. Celdas de pared 2× las del suelo: 4× menos CPU.

Orden del frame: `ApplyShadows` → `ApplyFloor` → `RL3D_ApplyWalls` (el tick de
luces lo hace `ApplyShadows`/`ApplyFloor`; las paredes reutilizan ese estado).

- Límites honestos: pared de un solo lado (dos `AddWall` para iluminar ambas
  caras), sin auto-oclusión entre paredes, las luces estáticas iluminan
  muros horneados pero no proyectan sombras dinámicas sobre ellos.

## 5g. Recepción de luz por VÉRTICE (`RL3D_VertexLight`) — agnóstica a planos

Los charcos (suelo/paredes) necesitan declarar el receptor. La OTRA vía
histórica (PS2/GameCube) no declara nada: **la luz se calcula por vértice** y
el hardware interpola. `RL3D_VertexLight(Mesh*, Matrix)` hace exactamente eso:

- Por cada vértice suma las luces activas en rango: caída lineal
  `(1 - d/radio) × eff` (la misma matemática del charco), anclaje aplicado
  (`Attach` funciona), colores emergen por suma aditiva (roja+azul → violeta
  en la geometría, igual que en el suelo) y el flicker/estilo escala el radio
  igual que en el splat. El resultado se escribe en `mesh->colors` (los
  reserva y re-sube el mesh la primera vez; después solo `UpdateMeshBuffer`
  del VBO de color, atributo 3 de raylib). El shader por defecto de raylib
  multiplica `textura × colDiffuse × vertexColor`: el mesh RECIBE la luz.
- **Receptor agnóstico a la geometría**: muros, pilares, props, personajes…
  cualquier mesh low-poly recibe luz sin declarar nada. Meshes compartidos:
  light+dibuja POR INSTANCIA (el VBO se actualiza por instancia).
- **Tesela tu geometría (~1 vértice por unidad)**: la luz se evalúa POR
  VÉRTICE — un muro largo de 8 esquinas tiene todas las esquinas fuera del
  radio de la lámpara y no recibe NADA (así se veía la pared en v0.7.0
  aunque el fallo grave fuera otro: ver 5f). `GenMeshPlane(len, h, len, h)`
  da una rejilla de ~1 unidad.
- **ALBEDO por pieza + ganancia**: el shader multiplica
  `albedo × vertexColor` (color original mezclado con la luz según
  distancia, lo que pide el modulate retro). `RL3D_VLIGHT_GAIN` (3.0, como
  el charco) compensa el oscurecimiento de multiplicar dos colores.
- **Sin sombras ni oclusores**: es la respuesta de la GEOMETRÍA, el vertex
  lighting retro no sombreaba; el sombreado fino (con forma de objeto y
  colores por luz) vive en los charcos (`ApplyFloor`/`ApplyWalls`). También
  sin bloom propio: la geometría iluminada no sangra.
- Coste: `nVértices × nLuces` — trivial en low-poly (la demo ilumina así
  muros de 135 vértices, pilares, pedestal, farolas y una esfera de 221).

En la demo "la galería" (v0.7) TODA la geometría sólida es vertex-lit: las
farolas auto-iluminan su propio cuerpo (emergente), la esfera recibe las
luces de la sala y en el APAGÓN la geometría queda negra salvo lo horneado.

## 5h. Presupuesto de luces (LOD) — el frame escalable (FASE 2)

Hoy el coste YA NO crece linealmente con el número de luces del nivel
(Quake 3 lo llamó *light budget*): `RL3D_SetLightBudget(nFull, nMid)` reparte
las luces dinámicas en TRES niveles, recalculados UNA vez por frame por
distancia al receptor (insertion sort en arreglo fijo, sin mallocs):

- **FULL (las nFull más cercanas al receptor)**: se propagan completas.
- **MID (las siguientes nMid)**: radio recortado a la potencia de 2
  inmediatamente inferior (en celdas: el bbox del splat y el número de rayos
  LOS escalan con el radio — el recorte ES la optimización).
- **GLOW (las restantes)**: NO propagan ni en el suelo, ni en las paredes,
  ni en el vertex light — solo su glow de presencia (`ApplyGlows` las dibuja
  igual). Un aporte CERO, no un aporte tenue: `RL3D_VertexLight` demuestra
  que un vértice dentro del radio de una luz GLOW recibe 0.

El receptor es la cámara de `RL3D_ApplyShadows` (la primera llamada del
frame); `RL3D_SetReceiver` lo fija a mano (top-down: el jugador). Defecto sin
budget: todo FULL (comportamiento v0.7 intacto). Las estáticas horneadas no
entran en el budget (su coste por frame ya es cero).

*Medición de la aceptación (sandbox llvmpipe+rlsw, 63 luces dinámicas,
288 celdas):* sin budget splat=1.12 ms / 4.4M celdas; con `8,8` splat=0.18 ms
/ 1.1M celdas — **6× menos splat**; las lejanías visuales las cubre el glow.
Celeron 847 pendiente del admin (contrato §6).

## 5i. Culling de propagación por sala (FASE 2)

`RL3D_Room(minX, minZ, maxX, maxZ)` fija la sala activa: cada luz dinámica
muere en el borde de su sala y no gasta NI UN SPLAT fuera. El recorte es
O(1) por luz (intersección del bbox del splat con la sala, en celdas, dentro
de `RLC_Splat` y de su LOS: los rayos tampoco se gastan fuera). Una luz cuyo
bbox cae entero fuera de la sala ni siquiera entra (`skippedRoom` en la
telemetría). `RL3D_ClearRoom()` la quita; las salas no apilan (cada llamada
sustituye). Lo horneado (estáticas) es global: el recorte gobierna la
PROPAGACIÓN dinámica.

*Medición (sandbox, 63 luces, media sala como sala):* roomSkip=26,
splat 1.12→0.54 ms; con budget 8+8, cells 1.1M→315k. Coste cruzado cero.

## 5j. Perfilado por subsistema y decisiones selladas (FASE 2)

`RL3D_GetFrameStats` expone el desglose del ÚLTIMO frame (el panel F1 del
demo lo muestra; el demo3d en `--shot` lo imprime en stderr como línea
`STATS ...` para las pruebas de aceptación): `full/mid/glow` (LOD),
`skippedRoom`, `splatCells`, y ms por subsistema: `base` (Frame + fusión de
horneadas), `splat`, `shadow` (raster de sombras de suelo), `pack`
(cuantizar+empaquetar+bloom), `upload` (subida del lightmap), `wall` (todo el
CPU de paredes), `glow` (billboards), `vertex` (vertex light acumulado).

**Decisiones selladas (no renegociar sin medir en el Celeron):**

1. **Arreglos estáticos.** `RL_MAX_LIGHTS = 64` (8 KB estáticos) y rejillas
   reservadas UNA vez en load-time. Cero mallocs por frame: direcciones
   estables, cache friendly, retro. El heap solo si un nivel real lo exige y
   NUNCA por frame.
2. **Cuantizar todo.** Bytes, no floats, en el campo y en los lightmaps.
3. **El radio del nivel MID es potencia de 2** en celdas: el splat barato no
   es un accidente, es la regla.
4. **Los tests de oro con GPU (`make test-golden`) son la puerta de toda
   fusión**: captura determinista (`RL3D_SetFixedTime` + `--quiet`) + diff
   por píxel contra `../../../test/rlight/golden/*.png`. Ninguna optimización entra si
   cambia la salida visual.

## 5k. Luces de área — la forma sin el coste de la forma (FASE 3)

`RL3D_AddAreaLight(a, b, r, color, intensidad, flicker)`: el segmento `a-b`
emite. La misma rejilla que RECIBE luz invierte su papel y EMITE: un solo
pase de splat con origen extendido (distancia celda→segmento, `t` clampeado
a [0,1]), NO un bucle de N luces — la técnica retro (Quake: *area lights se
aproximan con la propia rejilla*).

**Contrato de coste (medido, sandbox, escena base):**

| Concepto | Número |
|---|---|
| Splat del neón (12 unidades, r=4.5) | +0.13 ms sobre el base (0.40→0.53) |
| Mismo brillo con 20 luces puntuales | ~+0.8 ms (~6× más caro) |
| Slots del budget | **1** (`full` 4→5), no 20 |
| Glows | 1-6 billboards a lo largo del tubo |
| Vertex light | distancia vértice→segmento (arrays `ex/ey/ez` por luz) |
| Sombras de suelo del área | **NO** (fase 4); `shadowF` sin memset extra |
| Charco vertical en muros | **NO** (vía de luz puntual); los muros reciben por vertex light |

Detalles sellados: el bbox del splat es la CÁPSULA (A,B ± r); el LOS muestrea
K puntos a lo largo del segmento (K = clamp(len/(0.75r)+1, 1, 8), unión de
visibilidad, bbox extendido — el neón detrás de un pilar se apaga igual que
una farola); el budget ordena por el punto medio del segmento; las estáticas
horneadas aceptan área (hornear un neón = coste 0/frame). Color emisivo por
celda (lava abigarrada): fase posterior, horneado en load-time.

## 5l. Sombras de segundo nivel — penumbra, oclusión y LOS horneado (FASE 4)

Tres técnicas que obtienen calidad nueva de los datos que YA existen (cero
buffers extra, cero pasadas de render nuevas):

1. **Penumbra variable (un float por shape).** El ancho de la penumbra es
   triángulos semejantes: `bound × (altura_oclusor / altura_luz_sobre_
   oclusor)`, acotado a [1.5, RL3D_PENUMBRA_MAX] celdas (borde nunca más
   duro que el retro, nunca sombra que no muere). Luz alta = borde duro;
   luz rasante = sombra que se abre. Mismo cálculo en suelo y muros.
2. **Oclusión del vertex light (F9 en la demo).** `RL3D_SetVertexOcclusion(true)`:
   el segmento luz→vértice se muestrea contra los oclusores XZ existentes
   (`RL3D_CarveColumn`, los mismos del LOS): 3 muestras, early-out al primer
   bloqueo, origen en el punto más cercano del tubo para luces de área. OFF
   por defecto (retro intacto); meshes sin oclusores cerca pagan ~cero.
   Límite honesto: huellas XZ sin altura — un vértice por ENCIMA del
   oclusor también se bloquea.
3. **AO horneada (v0.11.0, coste CERO por frame).** `RL3D_BakeAO(strength)`
   en load-time: proximidad a muros (distancia punto-segmento) y columnas
   (8 direcciones de muestreo contra `occ`) multiplican la base horneada
   (stLevel/stR/stG/stB). El frame no sabe que existe; solo oscurece la luz
   horneada (limite honesto, como la AO de Doom). Medido: base 0.04 ms sin
   cambio; 0.32% de pixeles tocados en la demo.
4. **LOS horneado (principio 2 aplicado al raycast).** La visibilidad de una
   luz depende SOLO de origen + tipo/spot + oclusores: luz de posición fija
   = visibilidad CONSTANTE (el rayo radial a una celda no depende del largo
   total). Un plano `visB` por luz (`RLCVisCache`, reservado UNA vez al
   primer uso), clave origen+tipo+estampa de oclusores; el splat copia su
   bbox (memcpy) en vez de raycastear. El radio de horneo es el LOD completo
   (`rBake`): el flicker solo ENCOGE el disco, y un rc menor reusa el plano
   tal cual — las luces con flicker TAMBIÉN hornean. Luces dinámicas (ancla
   que se mueve) pierden la clave y pagan el raycast: su radio es pequeño.

**Coste medido (sandbox, escena base con los 4 pilares tallados):** splat
0.40 → 0.52 ms (la oclusión REAL cuesta +0.12 ms/frame); 60 luces + budget
0.06 → 0.16 ms. Sondeo de 1 luz de r=110 celdas: horneado 0.135 ms UNA vez,
0.004 ms después (27×). El raycast además pasó a DDA (Amanatides-Woo: visita
cada celda que cruza el rayo UNA vez; el marchado fijo pagaba 2.5 muestras
por celda) y tiene culling por bloques 16×16 de oclusores (luz sin oclusores
cerca: memset y fuera).

## 5m. GI horneada de 1 rebote (FASE 5)

`RL3D_BakeGI(strength)` en load-time, tras `BakeStatics`: cada celda de la
base horneada con nivel >= 40 re-emite su luz (color incluido: color
bleeding) con un splat de radio 2 unidades REUSANDO `RLC_Splat` — el rebote
pasa por el mismo LOS y respeta los oclusores. Suma aditiva con techo sobre
stLevel/stR/stG/stB. Cero estructuras dinámicas, un barrido secuencial.
Aceptación medida (tests): codo en L con LOS directo bloqueado recibe luz
por rebote (0 → 11); el frame budget NO cambia (base=0.04 ms verificado).

## 5n. Re-bake incremental por luz (FASE 5, item 3)

El aporte de CADA estática vive en sus propios planos L/R/G/B (`stOne`,
reservados lazy en el bake). `BakeStatics` = `bake_one` por luz +
`merge_statics` (suma con techo — asociativa, pixel-idéntica al bake
secuencial). `RL3D_RebakeStatic(id)` re-hornea UNA luz movida o cambiada:
memset de SUS planos, un splat, merge y re-aplicación de las capas AO/GI si
estaban horneadas (`giBaked/aoBaked` guardan su fuerza, y su ORDEN — GI
antes que AO en la demo: el orden cambia el píxel). El coste de edición
se paga por luz tocada, no por mapa. Verificado: rebake incremental ==
pipeline completo, pixel-idéntico (con y sin AO, y con el orden GI→AO).
Medido (8 estáticas): bake completo 0.43 ms vs re-bake de 1 luz 0.21 ms.
Límite honesto: si GI está horneada, re-aplicarla pasa por TODA la rejilla
(~9.4 ms con la escena de prueba) — el re-bake incremental brilla con la
base sola o con AO; con GI conviene re-hornear completo fuera del frame.
La demo lo muestra en vivo: **F10** mueve la antorcha horneada norte↔sur
(luz + cuerpo + re-bake, un 0.2 ms fuera del frame).

## 5o. Pack por rectangulo sucio (FASE 6.5)

Cuantizar + empaquetar + escaneo del bloom viven SOLO dentro del rectangulo
sucio del frame (zona horneada + bbox de cada splat + margen de bloom);
fuera de el la rejilla no cambia y el rgba anterior sigue valido. Pack
completo solo 1 frame tras un re-bake o cambio de calidad, y siempre con
estela. Las luces con eff=0 ni splattean (max +0 no escribe): en el apagon
el pack baja al bbox de la horneada. Pixel-identico verificado (7 escenas
A/B + goldens). Nuevas: `RLC_QuantizeRect` / `RLC_PackGlowRect`.

## 6. Presupuesto de coste (objetivo: muy muy ligero)

| Operación | Coste |
|---|---|
| splat de una luz | O(rayos ≤96 × pasos) + relleno del disco |
| estela | 1 multiplicación por celda tocada |
| cuantizado | 1 lookup por celda (solo si `SetQuality(n>0)`) |
| empaquetado | 1 pasada lineal a un buffer RGBA pequeño (rejilla a baja res) |
| sombras planares | proyecciones + hulls + relleno scanline (CPU, horneado) |
| bloom | 3 pasadas lineales sobre la rejilla (umbral + blur separable) |
| luces estáticas | 0 por frame (base horneada fusionada con max()) |
| luz anclada | 3 sumas por luz |
| paredes | por pared: mini-rejilla (largo×alto), splat + sombras + 1 subida |
| vertex light | nVértices × nLuces + 1 UpdateMeshBuffer por mesh/instancia |
| presupuesto LOD | 1 insertion sort de ≤RL_MAX_LIGHTS UNA vez por frame |
| culling por sala | O(1) por luz (intersección de bboxes) |
| por frame en GPU | 1 textura suelo + N textures pared + 1 quad velo + N billboards |

Sin shaders, sin render targets, sin sombras proyectadas por hardware. Todo
cabe en un C99 con raylib y compila en segundos.

**Contrato de la FASE 2 (medido en sandbox, llvmpipe+rlsw; el Celeron 847 es
el juez final pendiente del admin):** con 63 luces dinámicas y 288 celdas,
budget 8+8 mantiene el coste de propagación del baseline de 8 luces (splat
0.18 ms, celdas 1.1M vs 4.4M sin budget). Las fases 3-6 no pueden superar
estos números por subsistema sin justificarlo contra este contrato.

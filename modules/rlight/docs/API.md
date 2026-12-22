# API.md — referencia completa de rlight

Referencia de la API de rlight (prototipo de motor de iluminación retro para
raylib), su uso correcto y **el porqué de cada decisión de diseño**. El
"qué es la luz" teórico vive en [ENGINE.md](ENGINE.md); el análisis de técnicas
de origen, en [ANALYSIS-RETRO.md](ANALYSIS-RETRO.md). Este documento es el
manual práctico: qué se llama, en qué orden, y por qué es así.

---

## 0. Arquitectura en una página

```
rlight_core.h/.c   NUCLEO RECICLABLE (sin GPU): la luz como componente con
                   estado, el campo (rejilla con estela y oclusion), los
                   light styles de Quake, el fade, el cuantizado y el splat
                   con LOS. Todo lo de abajo se apoya aqui.
        ^
        |--------------------------------------|
        |                                      |
rlight2d.h/.c                          rlight3d.h/.c
VELO 2D con sombras + emisores         CHARCOS 3D en suelo/paredes + sombras
+ glows.                               proyectadas + vertex light + bloom.
```

La **misma `RLLight`** se usa en 2D y 3D: `rlight2d` y `rlight3d` solo la
*propagan* de forma distinta (campo de pantalla vs campo del mundo). Un juego
puede usar ambos a la vez (mapa 2D + escenas 3D) sin duplicar lógica.

Compilación: compila `src/rlight_core.c` + el componente que uses contra una
raylib 6 (estática o compartida). Los tests corren SIN ventana
(`make test`): la lógica pura se verifica headless.

---

## 1. `rlight_core` — la luz como componente

### 1.1 Ciclo de vida

```c
int id = RL3D_AddLight(pos, radio, color, intensidad);  // o RL2D_AddLight(...)
// ... configurar componentes sobre RLx_Get(id) o las funciones RLx_...
RLx_RemoveLight(id);      // o RLx_ClearLights() para vaciar todo
```

- `AddLight` = `AddTorch(..., flicker=0)`: luz estable.
- IDs reutilizables, **máximo `RL_MAX_LIGHTS` = 64** (define ajustable).
- Las luces VIVEN en un arreglo estático del componente; `RLx_Get(id)`
  devuelve el puntero para tocar campos directamente (deuda consciente:
  en un prototipo es más honesto exponer la struct que inventar 20 setters).

> **Por qué un componente con estado y no una función de dibujo.** Una
> `DrawLight(pos, color)` obliga al juego a reconstruir la animación de cada
> luz cada frame. El estado en la struct (estilo, fade, flicker, dueño)
> permite que el motor anime SOLO y el juego solo diga *qué* quiere ("esta
> lámpara parpadea", "esta se apaga en 2 s"). Es la diferencia entre invocar
> luces y tener un motor: la luz sigue viva aunque nadie la toque.

### 1.2 Campos de `RLLight` (rlight_core.h)

| Campo | Uso | Por qué existe |
|---|---|---|
| `pos` (`x,y,z`) | posición; en 3D la altura importa | la luz vive en el mundo, no en pantalla |
| `radius` | alcance en unidades de mundo | unidad de la caída lineal |
| `color` | color RGB del aporte | los colores EMERGEN por suma (rojo+azul=violeta) |
| `intensity` | base 0..1; el fade la anima | separar "cuánto" de "cómo anima" |
| `flicker`, `flickerSpeed` | parpadeo analógico por senos, amplitud 0..1 | alternativa barata al style; Diablo |
| `style`, `styleFps` | light style de Quake (string) | animación por TABLA, coste cero por frame |
| `fading`… | fade en curso (target, dur) | subir/bajar, fade-in/out, apagones |
| `type`, `dirx/y`, `aperture` | spot cónico en XZ | antorcha/foco de Doom |
| `owner` | id del emisor dueño (metadata) | la luz nace de un OBJETO (brasero, lámpara) |
| `blocked` | ¿proyectan sombra sus oclusores? | lava/objetos brillantes no se auto-sombra |
| `selfR` | radio del emisor: sus rayos propios no mueren dentro | un brasero no se hace sombra a sí mismo |
| `anchor`, `anchorOfs` | anclaje a un cuerpo del juego | la luz SIGUE a quien la lleva |
| `isStatic` | se hornea 1 vez y sale del bucle | coste por frame CERO |

### 1.3 Componentes por llamada

```c
void RLx_Move(int id, VectorN pos);          // recolocar (teletransporte)
void RLx_Fade(int id, float target, float dur);  // animar intensidad
void RLx_PlayStyle(int id, const char *s, float fps); // estilo Quake (NULL = off)
void RLx_SetSpot(int id, VectorN dir, float apertureRad); // punto -> spot
void RLx_SetPoint(int id);                   // spot -> punto
void RLx_SetOwner(int id, int owner);
void RLx_SetBlocked(int id, bool blocked);   // default: true (sombra si)
void RLx_Attach(int id, const Vector3 *tracked, Vector3 ofs); // SOLO 3D
void RLx_Detach(int id);
void RLx_SetStatic(int id, bool on);         // SOLO 3D (hornea el suelo)
```

#### Light styles de Quake (presets incluidos)

El string avanza a `styleFps` pasos/segundo; cada letra es un nivel
(`a`=apagada … `z`=máximo). **Gana al flicker analógico** si está activo.

| Preset | Efecto |
|---|---|
| `RL_STYLE_NORMAL` (`"m"`) | nivel fijo medio |
| `RL_STYLE_FLICKER` | parpadeo eléctrico irregular |
| `RL_STYLE_SLOW_PULSE` / `RL_STYLE_GENTLE_PULSE` | pulso lento / suave y largo |
| `RL_STYLE_CANDLE` | vela (largo apagado + subida gradual) |
| `RL_STYLE_FAST_STROBE` / `RL_STYLE_SLOW_STROBE` | estroboscopio |
| `RL_STYLE_FLICKER2` / `RL_STYLE_FLUORESCENT` | neón enfermo / fluorescente que alterna |

Estilos propios: cualquier string, p.ej. `"nopqrstuvwxyzzyxwvuts"` = pulso de
amplitud completa. (La demo 3D los usa para sus 6 fases etiquetadas.)

> **Por qué light styles de tabla.** Carmack los inventó para animar luces
> SIN coste: en vez de calcular senos/evaluar scripts por luz y frame, se
> indexa un string preautorado por los diseñadores de niveles. Cero floats,
> cero ramas, resultados idénticos entre máquinas, y el diseñador edita la
> "partitura" de la luz como texto. Para un Celeron es la diferencia entre
> animar 32 luces y mirar 32 tablas.

#### Anclaje (`RL3D_Attach`) — 3D

```c
Vector3 orbPos;                       // TU variable (tu cuerpo, tu NPC...)
RL3D_Attach(idEsfera, &orbPos, (Vector3){0, 0.2f, 0});
```

Cada frame el motor recoloca la luz en `*tracked + ofs`. Tú mueves tu cuerpo
y la luz sigue sola; nunca escribe en tu variable. `Detach` la deja libre.

> **Por qué puntero y no "Move() cada frame".** El anclaje elimina una clase
> entera de bugs de sincronización (la luz rezagada un frame respecto al
> cuerpo, la luz que se queda atrás al teletransportar). Es el patrón
> "attach to bone" de los motores de 6ª generación, reducido a un puntero.

#### Fade

`RL3D_Fade(id, 0.0f, 1.0f)` anima la intensidad hasta 0 en 1 s y termina
sola. Encadenable: al terminar el fade el motor no hace nada especial; el
juego decide (la demo re-enciende las farolas cuando acaba el apagón).

### 1.4 El campo: rejilla, estela, oclusión, cuantizado

Internamente cada componente propaga las luces sobre una `RLGrid` (rejilla
baja-resolución con `level` 0..255 y color RGB acumulado):

- `RLC_Splat(g, info)`: siembra la luz con **caída lineal** `(1 - d/radio) × eff`
  y raycast LOS contra los oclusores: lo que queda DETRÁS de una columna
  recibe 0 (sombra real con borde duro). Semántica `max`: solo SUBE valores,
  así que un splat a intensidad 0 no escribe ni una celda (v0.14.1).
- `RLC_Frame(g)`: aplica la **estela** (decay por frame) o limpia. 0 = sin
  estela; 0.9 = fósforo de CRT.
- `RLC_Quantize(g, levels)`: escalonado retro de niveles (0 = suave).
  Variantes `RLC_QuantizeRect` / `RLC_PackGlowRect` (v0.14.1): igual, pero
  SOLO dentro de un rectángulo — el pack por rectángulo sucio del motor 3D
  las usa para no re-empaquetar lo que no cambió. Las globales delegan en
  ellas con el rectángulo completo.
- `RLC_SetOcc / ClearOcc`: marcar celdas bloqueadas.

> **Por qué una rejilla baja-res y no un píxel por píxel.** Un lightmap a
> resolución de pantalla (el camino "moderno") son millones de muestras por
> frame. Diablo/Ultima propagaban en una rejilla de pocas decenas de celdas y
> dejaban que el BILINEAR del draw hiciera el suavizado gratis en la GPU:
> 70k celdas × pocas luces caben en un Celeron de 1999... y en uno de 2011.
> El efecto secundario deseado: el gradiente suave y "gordo" del look retro.

> **Por qué caída lineal y no inversa-cuadrada.** Físicamente correcta es
> `1/d²`, pero en rangos cortos se quema cerca y muere lejos; los juegos
> retro (Doom, Diablo, Quake) usaron rampas lineales o exponenciales
> ajustadas a ojo. La lineal da el halo redondo y legible de las antorchas.

> **Por qué estela con decay y no partículas.** La persistencia es una
> multiplicación por celda del frame anterior: 1 op por celda tocada, sin
> allocation, sin partículas. Al mover la luz, el charco anterior se apaga
> gradualmente: estela fósforo gratis.

---

## 2. `rlight2d` — velo con sombras (pantalla)

### 2.1 Uso por frame

```c
RL2D_Init(ancho, alto, escala, ambient);   // 1 vez
// por frame:
BeginDrawing();
    ...tu escena...
    RL2D_ApplyDarkness();   // velo oscuro + sombras recortadas por oclusores
    ...tus emisores...      // se dibujan ENCIMA: se ven auto-iluminados
    RL2D_ApplyGlows();      // halo aditivo de color por luz
EndDrawing();
// sin emisores: RL2D_Composite() = ApplyDarkness + ApplyGlows
```

`RL2D_Init(w, h, scale, ambient)`: `scale` = píxeles de pantalla por celda de
rejilla (32 = lightmap de w/32 × h/32 celdas; súbelo en máquinas humildes).

Oclusores: `RL2D_CarveOccluder(Rectangle r)` en PÍXELES de pantalla (las
columnas de tu mapa): recortan el velo → sombra proyectada desde cada luz.

### 2.2 Tuning

| Define | Default | Qué hace |
|---|---|---|
| `RL2D_GLOW` | 0.4 | fuerza del halo aditivo |

`SetQuality`, `SetSmooth`, `SetTrail`, `SetAmbient` funcionan igual que en 3D
(§3.4).

> **Por qué velo + emisores encima y no "luz multiplicada por albedo".** El
> look 2D (la sala oscura del demo) sale de OSCURECER el mundo con un velo y
> SUMAR la luz encima: es exactamente lo que hacían los juegos de paleta
> (oscurecer con rampas de color) y permite emisores sin material emisivo:
> lo que se dibuja encima del velo simplemente BRILLA. En 3D se mantiene la
> misma idea con la pasada de charcos aditivos.

---

## 3. `rlight3d` — el motor 3D completo

### 3.1 Inicialización

```c
RL3D_Init(minX, minZ, maxX, maxZ, cells, ambient);  // rect del suelo + celdas
// cells = resolucion de la rejilla del suelo a lo largo de X
// (288 en el demo; 144 en maquinas humildes: --cells en el demo3d)
RL3D_SetTrail(0.0f);          // estela (fosforo)
RL3D_SetQuality(0);           // escalones retro (0 = continuo)
RL3D_SetSmooth(true);         // bilinear (Diablo) vs bloques
RL3D_SetVeil(0.5f);           // si usas velo
```

### 3.2 Las TRES formas de recibir luz (y cuándo usar cada una)

| Vía | Qué es | Cuándo |
|---|---|---|
| **Charco del suelo** (`ApplyFloor`) | lightmap sobre y=0, aditivo, con sombras proyectadas y bloom | cualquier suelo; es la base |
| **Charco de pared** (`AddWall` + `ApplyWalls`) | mini-lightmap por muro, con sombras sobre el muro | superficies verticales IMPORTANTES (salas) |
| **Vertex light** (`RL3D_VertexLight`) | la luz evaluada por vértice del mesh, vía PS2/GCN | CUALQUIER geometría, sin declarar receptores |

Las tres se SUMAN (la demo usa las tres a la vez). No son redundantes: el
charco da el gradiente suave y las sombras; el vertex light da la respuesta
del material en cualquier cuerpo. Y desde v0.13 hay una cuarta vía, para el
JUEGO y no para el render: **leer el campo ya calculado** con
`RL3D_Sample(x, z)` / `RL3D_SampleColor(x, z, &out)` (FASE 6, O(1)) —
sigilo, IA que ve la luz, mecánicas (sección 3.10).

#### 3.2.1 Paredes con luz y sombras

```c
// la normal queda a la IZQUIERDA de A->B visto desde arriba (n = (-dz,0,dx)):
// pasa A y B en el orden que deje la normal mirando al INTERIOR de tu sala
RL3D_AddWall((Vector3){-12,0,-10}, (Vector3){12,0,-10}, 4.0f);
// por frame (dentro de BeginMode3D, tras ApplyFloor):
RL3D_ApplyWalls();
```

Cada pared tiene SU mini-rejilla (u=largo, v=alto, celdas 2× las del suelo =
4× menos CPU), su textura y su quad aditivo. Recibe el mismo splat con LOS
que el suelo, las mismas sombras proyectadas (la elipse de la esfera sube y
baja por el muro), la misma estela y el mismo bake.

Plan B de GPU: `RL3D_SetWallDepthTest(false)` dibuja el quad sin depth test
si tu GPU rasteriza el quad detrás de la geometría (artefacto: la luz del
muro puede pintar sobre oclusores cercanos). `RL3D_WALL_EPS` (0.25) es el
despegue del quad respecto a la línea del muro: súbelo si tus muros son
gruesos.

> **Por qué quads con textura y no shader de luz.** El lightmap precalculado
> en textura es LA técnica de la época (Quake, Half-Life): la GPU solo hace
> una lectura de textura por píxel. Un shader con N luces por píxel sería
> N× más caro por fragmento y rompería el presupuesto del Celeron.

#### 3.2.2 Vertex light — receptor agnóstico a planos

```c
// por frame, antes de dibujar el mesh, con SU transform:
RL3D_VertexLight(&miMesh, miTransform);
DrawMesh(miMesh, miMaterial, miTransform);
```

- Por cada vértice suma las luces activas en rango: caída lineal × eff
  (misma matemática del charco), anclaje aplicado, colores que emergen.
- Escribe `mesh->colors` (los reserva y re-sube el mesh la 1ª vez; luego
  `UpdateMeshBuffer` del VBO de color — atributo 3 de raylib — por frame).
- El shader por defecto de raylib multiplica `textura × colDiffuse ×
  vertexColor`: con un Material por pieza y su albedo, cada cuerpo muestra
  **su color original mezclado con la luz según la distancia**.
- **TESela tu geometría (~1 vértice por unidad)**: la luz se evalúa por
  VÉRTICE; un muro largo de 8 esquinas queda fuera del radio y no recibe
  nada. `GenMeshPlane(len, h, (int)len, (int)h)` da la rejilla lista.
- Meshes compartidos (un pilar, 4 instancias): light+dibuja POR INSTANCIA.
- Límites honestos: sin sombras ni oclusores y sin bloom (el vertex lighting
  retro no los tenía); el sombreado fino vive en los charcos.
- `RL3D_VLIGHT_GAIN` (3.0): multiplicar albedo×luz oscurece; la ganancia
  iguala el brillo del charco (`RL3D_POOL_GAIN` = 3.0).

> **Por qué vertex lighting y no luces por píxel en shader.** Es la vía
> PS2/GameCube: interpolación de hardware GRATIS, coste CPU de
> `nVértices × nLuces` (trivial en low-poly), y resuelve la queja de fondo:
> recibir luz NO puede depender de declarar planos receptores. Cualquier
> cuerpo — un personaje, un prop importado — recibe luz sin configurar
> nada. Además su look (gradientes gordos por la malla) ES el look retro.

### 3.3 Sombras

Dos tecnologías complementarias:

```c
// (a) OCLUSORES del campo (sombra con forma en el CHARCO, por LOS):
RL3D_CarveColumn(x, z, w, d);   // huella XZ de una columna/pilar
RL3D_ClearOccluders();          // al reconstruir la escena

// (b) SOMBRAS PROYECTADAS planares (Blinn 1988): forma REAL del objeto,
// proyectada desde cada luz al suelo Y a los muros:
RL3D_ClearShadows();                        // cada frame, antes de anadir
RL3D_AddShadowBox(centro, semiejes);        // cubo/pilar -> cuñas nitidas
RL3D_AddShadowSphere(centro, radio);        // esfera -> elipse
RL3D_AddShadowPoints(pts, n);               // cuerpo generico (copia los pts)
RL3D_AddShadowModel(modelo, pos);           // AABB del mesh en 1 call
```

Sombras **POR LUZ**: cada luz rasteriza su factor y lo multiplica en SU
aporte (campo `shadowF` en `RLC_SplatInfo`), así la sombra que apaga a la
luz roja queda iluminada por la azul — **sombras de colores emergen** sin
nada extra. `SetBlocked(id, false)` excluye a una luz (lava, emisores
brillantes). `selfR` evita que un emisor se haga sombra a sí mismo.

> **Por qué Blinn planar y no shadow maps.** Los shadow maps (PC de la época
> ya los tenía) necesitan render extra de escena POR LUZ y filtros para no
> pixelar: imposible en el presupuesto. La proyección planar de Blinn (1988,
> juegos de 64/128 bits) se resuelve en CPU con geometría barata: proyectar
> los puntos del shape desde la luz al plano y rellenar scanlines. Nitidez
> a resolución de pantalla, coste O(puntos), y las sombras de colores son
> GRATIS porque cada luz multiplica su propio factor.

> **Por qué `AddShadowModel` acepta el AABB y no la malla exacta.** Proyectar
> 8 esquinas de la caja envolvente es O(8); proyectar 10k vértices por luz
> por frame no es retro. Para pilares/torres el AABB ES la sombra correcta;
> para cuerpos finos está `AddShadowPoints` (le pasas TÚ los puntos que
> definen el volumen).

### 3.4 Luces estáticas horneadas

```c
RL3D_SetStatic(idTorch, true);
RL3D_BakeStatics();        // 1 vez tras crear la escena (re-hornear si cambian)
// ...BakeAO / BakeGI si se quiere (una vez, en load-time)...

// EDICION en caliente (FASE 5.3, v0.14): re-hornea SOLO esa luz
RL3D_Move(idTorch, nuevaPos);
RL3D_RebakeStatic(idTorch);   // luz + re-aplica AO/GI en su orden original
```

Se hornean en el charco base del suelo Y de las paredes (fusión por `max()`),
fuera del bucle dinámico: **coste por frame CERO**. Sin estilo ni flicker
(lo horneado no parpadea; usa `RL_STYLE_NORMAL`). El APAGÓN de la demo es la
prueba: todo lo dinámico a negro y la esquina de la antorcha sigue iluminada.

`BakeStatics` guarda el aporte de CADA estática en planos propios y los
fusiona (suma con techo, pixel-idéntico al bake secuencial): mover una luz y
llamar `RL3D_RebakeStatic(id)` cuesta lo que cuesta ESA luz, no el mapa.
La demo lo enseña en vivo: **F10** mueve la antorcha horneada norte↔sur.

> **Por qué bake.** Es el lightmap de Quake aplicado a luces puntuales: lo
> que no se mueve no se recalcula. Un nivel con 20 antorchas fijas no paga
> ni una de ellas por frame. Los planos por luz añaden la pieza que le faltaba
> al lightmap de Quake: la EDICIÓN barata (su re-bake incremental).

> **Límite honesto:** si GI está horneada, `RebakeStatic` re-aplicarla es
> O(rejilla) (~9.4 ms en la escena de prueba) — llámalo fuera del frame, o
> re-hornea completo en load. Con la base sola o con AO es barato siempre.

### 3.5 Glows, velo, bloom

```c
RL3D_ApplyGlows(cam);  // billboard aditivo en cada luz (presencia/emisor)
RL3D_ApplyVeil();      // velo de oscuridad en pantalla (opcional con vertex light)
```

- Bloom (`RL3D_BLOOM_THRESHOLD` 120, `RL3D_BLOOM_RADIUS` 2 celdas): umbral +
  box blur separable SOLO en el bounding box del halo — "el neón sangra en
  el material" sin framebuffer extra.
- El velo es un quad fullscreen con la oscuridad del ambient. Con geometría
  vertex-lit puede no hacer falta (la demo v0.7 lo dejó: la sala ES el fondo
  negro) — un quad fullscreen menos en el Celeron.

### 3.6 Orden del frame 3D (regla de oro)

```c
BeginDrawing();
    ClearBackground(...);
    BeginMode3D(cam);
        RL3D_ApplyShadows(cam);              // 1. tick de luces del frame
        ...vertex light + dibuja tu geometria... // 2. receptores por vertice
        RL3D_ApplyFloor();                   // 3. charco del suelo
        RL3D_ApplyWalls();                   // 4. charcos de los muros
        ...meshes que deben leerse sobre los charcos (esfera, NPC)...
        RL3D_ApplyGlows(cam);                // 5. billboards
        ...emisores (cubo lava, llama)...    // 6. ENCIMA de todo
    EndMode3D();
    RL3D_ApplyVeil();                        // 7. solo si usas velo
EndDrawing();
```

`ApplyShadows` hace el TICK (fade/styles/anchor) y debe ir primero: los
charcos y el vertex light reutilizan ese estado. Tras el último draw del
motor, raylib deja la textura del último lightmap activada — el motor ya
restaura la textura por defecto (`rlSetTexture`), pero si dibujas primitivos
crudos (`DrawCube3D`) inmediatamente después y ves textures raras, esa es la
caja a mirar.

### 3.7 Tuning 3D (defines)

| Define | Default | Qué hace |
|---|---|---|
| `RL3D_POOL_GAIN` | 3.0 | fuerza del charco (atraviesa el velo) |
| `RL3D_VLIGHT_GAIN` | 3.0 | fuerza del vertex light |
| `RL3D_GLOW` | 0.35 | fuerza del billboard de presencia |
| `RL3D_GLOW_RADIUS` | 1.4 | radio del halo de presencia (no es neblina) |
| `RL3D_WALL_EPS` | 0.25 | despegue del quad de pared (geometría gruesa) |
| `RL3D_VEIL` | 0.5 | fracción de ambient que oscurece el velo |
| `RL3D_BLOOM_THRESHOLD` | 120 | nivel del charco donde el neón sangra |
| `RL3D_BLOOM_RADIUS` | 2 | radio del blur del bloom (celdas) |
| `RL3D_MAX_WALLS` | 8 | paredes simultáneas |
| `RL3D_MAX_SHADOWS` / `RL3D_MAX_SHADOW_PTS` | 32 / 16 | shapes proyectados |

---

### 3.8 Presupuesto de luces, salas y telemetría (FASE 2, v0.8)

```c
void RL3D_SetLightBudget(int nFull, int nMid); // LOD del frame
void RL3D_SetReceiver(Vector3 pos);            // referencia del LOD
void RL3D_Room(float minX, float minZ, float maxX, float maxZ); // sala activa
void RL3D_ClearRoom(void);
void RL3D_GetFrameStats(RL3DFrameStats *out);  // telemetria del ULTIMO frame
```

- **Budget (estilo Quake 3):** las `nFull` luces más cercanas al receptor se
  propagan completas; las siguientes `nMid` con el radio recortado a potencia
  de 2; el resto NO propaga (solo su glow de presencia). Recalculado 1 vez
  por frame, sin mallocs. Defecto: todo completo. El receptor es la cámara de
  `ApplyShadows`; `SetReceiver` lo fija a mano. Las estáticas horneadas no
  entran en el budget. Gobierna suelo, paredes Y vertex light.
- **Sala:** cada luz dinámica muere en el borde de la sala activa (recorte
  O(1); ni un splat fuera, ni un rayo LOS). Coordenadas de mundo. No apila.
- **Telemetría:** `full/mid/glow`, `skippedRoom`, `splatCells` y ms por
  subsistema (`base, splat, shadow, pack, upload, wall, glow, vertex`). El
  demo3d la muestra en F1 y la imprime en stderr (`STATS ...`) en `--shot`.

Receta de nivel grande:

```c
RL3D_SetLightBudget(8, 8);        // 8 completas + 8 baratas; el resto glow
RL3D_Room(sala.x0, sala.z0, sala.x1, sala.z1); // por frame, al cambiar de sala
```

Hook SOLO de verificación (no usar en juego): `RL3D_SetFixedTime(t)` congela
el reloj del motor para capturas deterministas (`t < 0` = reloj real). Es la
base de los tests de oro: `make test-golden` compara por píxel la captura
contra `../../../test/rlight/golden/*.png` (regenerar con `make golden-update` SOLO en
cambios visuales intencionales).

### 3.9 Luces de área (FASE 3, v0.9)

```c
int RL3D_AddAreaLight(Vector3 a, Vector3 b, float radius, Color color,
                      float intensity, float flicker); // segmento emisor
```

- **Qué es:** el segmento `a-b` EMITE luz (neón de techo, tira LED, lava).
  La rejilla del campo resuelve la distancia celda→segmento (proyección con
  `t` clampeado a [0,1]): el resultado es la FORMA del emisor — una banda
  bajo el tubo, no un círculo — con la misma caída lineal que una luz
  puntual. Mover `a` (o borrar y re-crear) mueve el tubo entero.
- **Coste (el contrato de la fase):** UN solo splat de origen extendido, NO
  un bucle de N luces. Mide como UNA luz en el budget de la Fase 2 (ocupa
  1 slot `full`, no N). Medición de aceptación (sandbox, escena base):
  splat 0.40→0.53 ms con el neón de 12 unidades encendido; una tira
  equivalente con 20 luces puntuales costaría ~6× más. El vertex light
  también usa distancia vértice→segmento: los muros y meshes reciben la
  banda por la vía PS2/GCN, sin código nuevo.
- **Límites honestos (fase 4):** el área NO rasteriza sombras de suelo ni
  deja charco vertical en los muros (el charco es la vía de luz puntual; los
  muros igual reciben por vertex light). No soporta anclaje
  (`RL3D_Attach`): un neón de techo no se mueve; si necesitas moverlo,
  `RL3D_Move(id, nueva_pos_a)` desplaza el extremo B con él.
- **Color emisivo por celda** (lava con zonas naranjas/amarillas): horneado
  en load-time, fase posterior — documentado, no implementado.
- **Glows:** la tira emite 1-6 billboards de muestra a lo largo del segmento
  (según longitud), no uno por unidad.
- **Demo:** tecla **F8** conmuta el neón del techo en vivo (alta/baja real).

Receta:

```c
int neon = RL3D_AddAreaLight((Vector3){-6,3.7f,-5.5f}, (Vector3){6,3.7f,-5.5f},
                             4.5f, (Color){90,220,255,255}, 0.9f, 0.0f);
```

### 3.10 Sombras de segundo nivel, GI horneada, re-bake y lectura del campo (FASE 4–6)

```c
void RL3D_SetVertexOcclusion(bool on);       // F9 en la demo (defecto OFF)
void RL3D_BakeAO(float strength);            // load-time, coste 0/frame
void RL3D_BakeGI(float strength);            // FASE 5: 1 rebote, coste 0/frame
void RL3D_RebakeStatic(int id);              // FASE 5.3: re-hornea UNA estática
unsigned char RL3D_DebugShadowCell(int gx, int gz); // SOLO verificacion
unsigned char RL3D_DebugStaticCell(int gx, int gz); // SOLO verificacion
```

- **Penumbra variable:** automatica. El borde de la sombra se difumina con
  la geometria luz-oclusor (triángulos semejantes): luz alta = borde duro,
  luz rasante = sombra que se abre. Tuning: `RL3D_PENUMBRA_MAX` (6.0
  celdas). Cero pasadas nuevas: un float por shape.
- **Oclusión del vertex light:** con `RL3D_SetVertexOcclusion(true)`, los
  meshes vertex-lit muestrean el segmento luz→vértice contra los oclusores
  XZ de `RL3D_CarveColumn` (3 muestras, early-out). La demo lleva los
  pilares tallados: **F9** lo conmuta en vivo. OFF por defecto = motor
  retro intacto. Límite honesto: huellas XZ sin altura.
- **GI horneada (1 rebote):** `RL3D_BakeGI(0.35f)` DESPUÉS de
  `BakeStatics` (y antes de `BakeAO`): cada celda iluminada re-emite una
  fracción de SU luz (con su color) a las vecinas reusando el splat con LOS
  — el rebote respeta oclusores: un pasillo en L recibe luz en el codo sin
  ruta directa. Todo en load-time; el frame no paga nada. Solo suelo
  horneado; las dinámicas no rebotan.
- **Lectura del campo (FASE 6, O(1)):**
  `unsigned char RL3D_Sample(float x, float z)` devuelve el nivel cuantizado
  (0..255) del suelo del ÚLTIMO frame; `RL3D_SampleColor(x, z, &out)` el
  tinte. Indexan la rejilla que el render ya calcula: gameplay (sigilo,
  IA, mecánicas de luz) sin tocar el render. Fuera de la rejilla: 0.
- **AO horneada:** `RL3D_BakeAO(0.7f)` DESPUÉS de `BakeStatics`: sombras
  de contacto de esquinas (muros + columnas talladas) multiplicadas en la
  base horneada UNA vez en load-time — el frame no paga nada. Solo oscurece
  la luz horneada; las dinámicas no la ven (como la AO de Doom).
- **LOS horneado:** automatico e invisible — la visibilidad de toda luz de
  posición fija se calcula UNA vez y se reutiliza por memcpy (flicker que
  solo encoge el radio también reutiliza). El coste de tener sombras reales
  en el campo quedó medido en +0.12 ms/frame (ENGINE.md 5l).
- **Re-bake incremental (FASE 5.3):** `RL3D_Move(id, pos)` +
  `RL3D_RebakeStatic(id)` re-hornea SOLO esa estática (sus planos propios +
  merge; re-aplica AO/GI si estaban horneadas, en su orden original).
  Pixel-idéntico al bake completo; el coste de edición es por luz tocada,
  no por mapa. Límite: con GI horneada la re-aplicación es O(rejilla) —
  la demo lo enseña en vivo con **F10** (antorcha norte↔sur).

## 4. Recetas rápidas

```c
// LINTERNA del jugador (3D): sigue al cuerpo, spot hacia el mouse/direccion
Vector3 playerPos; Vector2 aimDir;
int id = RL3D_AddLight(playerPos, 9.0f, (Color){255,240,210,255}, 1.0f);
RL3D_SetSpot(id, (Vector3){aimDir.x, 0, aimDir.y}, 0.5f);
RL3D_Attach(id, &playerPos, (Vector3){0, 1.6f, 0});

// ANTORCHA de pared que no cuesta nada por frame
int t = RL3D_AddTorch(posPared, 5.0f, (Color){255,150,50,255}, 0.9f, 0.0f);
RL3D_SetStatic(t, true); RL3D_BakeStatics();

// La MISMA antorcha, arrancada de la pared y re-colocada en caliente
RL3D_Move(t, nuevaPos);
RL3D_RebakeStatic(t);   // re-hornea SOLO esa luz (F10 en la demo)

// LAMPARA que se rompe: apagon con fade y rebote con flicker
RL3D_Fade(idLampara, 0.0f, 0.15f);
// ...y 2 segundos despues:
RL3D_Get(idLampara)->flicker = 0.6f; RL3D_Fade(idLampara, 1.0f, 0.5f);

// BALA trazadora: luz anclada al proyectil + estela
RL3D_SetTrail(0.85f);                 // una vez, al init
int b = RL3D_AddTorch(pos, 2.0f, (Color){255,200,120,255}, 0.8f, 0.0f);
RL3D_Attach(b, &bulletPos, (Vector3){0,0,0});
// al morir la bala: RL3D_Fade(b, 0.0f, 0.3f) y RemoveLight cuando termine

// NPC que lleva una linterna con sombras de SU cuerpo
RL3D_AddShadowModel(npcModel, npcPos);   // cada frame (o AddShadowPoints)
```

---

## 5. Errores comunes (síntomas exactos)

| Síntoma | Causa | Solución |
|---|---|---|
| La pared no recibe luz | muro sin teselar (8 esquinas fuera del radio) | `GenMeshPlane(len,h,(int)len,(int)h)` |
| Un cuadrado de luz en un sitio que no encaja | xform compuesto en orden inverso | en raylib 6, `MatrixMultiply(A,B)` aplica B primero: colocar es `MM(rx, MM(ry, t))` |
| Muros y suelo negro salvo charcos | geometría dibujada bajo el velo | vertex-lit se dibuja DESPUÉS del velo (o sin velo) |
| El charco aparece "recortado" por cajas | oclusores viejos de la escena anterior | `ClearOccluders()` antes de reconstruir |
| La luz hace sombra sobre sí misma | emisor sin `selfR` | `RL3D_Get(id)->selfR = 0.5f` |
| Todo se ve del color del último lightmap | primitivos crudos tras el motor | el motor ya restaura la textura; revisa orden de draws |
| Vertex light "no llega" a un mesh grande | falta de teselado | ~1 vértice por unidad |
| Pared con luz invertida (brillo arriba) | orden A→B del `AddWall` | la normal queda a la izquierda de A→B visto desde arriba |
| 20 fps con muchas luces | presupuesto: hasta 64 luces × splat | usa `SetStatic`+bake para las fijas; baja `cells`; menos luces dinámicas |

---

## 6. Decisiones de diseño (resumen con porqués)

1. **Luz = componente con estado**, no función de dibujo (§1.1): el motor
   anima, el juego declara.
2. **Campo en rejilla baja-res** con bilinear gratis (§1.4): presupuesto
   Celeron + look retro; 70k celdas en vez de 2M píxeles.
3. **Caída lineal** y no 1/d²: rampa legible de la época (§1.4).
4. **Light styles de Quake** por tabla (§1.3): animación de luces a coste
   cero y editable como texto.
5. **Estela por decay** (§1.4): persistencia fósforo en 1 op por celda.
6. **Velo + suma aditiva** (§2.2): oscurecer el mundo y sumar la luz es la
   técnica de paleta; los emisores brillan sin material emisivo.
7. **Sombras por LOS en el campo** (§1.4): sombras reales con la MISMA
   rejilla que la luz, sin segundo sistema.
8. **Sombras proyectadas planares (Blinn)** por luz (§3.3): forma real del
   objeto sin shadow maps; sombras de colores emergen del factor por luz.
9. **Estáticas horneadas** (§3.4): lo fijo no se paga por frame (lightmap de
   Quake para luces puntuales).
10. **Paredes como mini-lightmaps** (§3.2.1): la misma matemática del suelo,
    reciclada; el receptor vertical se declara UNA vez y cuesta 4× menos.
11. **Vertex lighting PS2/GCN** (§3.2.2): recibir luz agnóstico a planos,
    interpolación gratis del hardware, look retro auténtico.
12. **Bloom local por umbral+blur** (§3.5): "neón que sangra" sin framebuffers.
13. **Todo define-ajustable** (§3.7): el prototipo expone los números con
    defaults razonables; ninguna constante mágica enterrada.
14. **CPU raster, GPU solo dibuja** (§3.2.1): el motor calcula luz como en
    1996-2004 y usa la GPU solo para componer — funciona igual en software
    renderer, iGPU humilde o GPU real.
15. **Re-bake incremental por planos** (§3.4, v0.14): el lightmap de Quake
    pagaba la edición re-horneando el mapa entero; aquí cada estática guarda
    SU aporte y `RL3D_RebakeStatic(id)` paga solo la luz tocada.
16. **Pack por rectángulo sucio** (§7, v0.14.1): tactica de dirty-rects de
    los scrollgames — si la rejilla no cambió fuera de una zona, su lightmap
    empaquetado sigue valido; el apagón estable no empaqueta casi nada.

## 7. Presupuesto de coste por frame

| Operación | Coste |
|---|---|
| splat de una luz | O(rayos ≤96 × pasos) + relleno del disco; **0 si eff=0** (no escribe nada) |
| estela | 1 multiplicación por celda tocada |
| cuantizado | 1 lookup por celda (solo si `SetQuality(n>0)`), SOLO en el rect sucio |
| empaquetado | SOLO el rectángulo sucio del frame (v0.14.1): zona horneada + bboxes de splat + margen de bloom |
| bloom | 3 pasadas lineales sobre la rejilla del halo (escaneo acotado al rect sucio) |
| sombras planares | proyecciones + hulls + scanlines (CPU) |
| luces estáticas | 0 por frame (base horneada, fusión max) |
| re-bake de UNA estática | ~1 splat + merge (0.2 ms medido con 8 estáticas); con GI horneada, O(rejilla): fuera del frame |
| luz anclada | 3 sumas por luz |
| vertex light | nVértices × nLuces + 1 UpdateMeshBuffer por instancia |
| paredes | por pared: mini-rejilla + splat + sombras + 1 subida |
| presupuesto LOD | 1 insertion sort de ≤RL_MAX_LIGHTS, 1 vez por frame |
| culling por sala | O(1) por luz (intersección de bboxes) |
| GPU | 1 textura suelo + N textures pared + N billboards + quads aditivos |

**Convenciones de coste de la API (freeze v0.8, extendido hasta v0.14):**
`RL3D_Init`, `RL3D_BakeStatics`, `RL3D_BakeAO`, `RL3D_BakeGI` y
`RL3D_AddWall` son LOAD-TIME ONLY (reservan y hornean); `RL3D_Move`,
`RL3D_Fade`, `RL3D_PlayStyle`, `RL3D_SetReceiver`, `RL3D_SetLightBudget` y
`RL3D_Room` son O(1) y llamables por frame; `RL3D_RebakeStatic` es de
EDICIÓN (por luz tocada — barato salvo con GI horneada, véase 3.4);
`RL3D_ApplyShadows/ApplyFloor/ApplyWalls/ApplyGlows/VertexLight` son el
trabajo del frame (desglose en `RL3D_GetFrameStats`) y respetan el LOD y la
sala activa. Desde v0.14.1 el pack del frame es por rectángulo sucio: en
escenas estáticas o apagones, cuantizar/empaquetar/bloom solo tocan la zona
cambiada. La FASE 3-6 no pueden superar el contrato de ENGINE.md.

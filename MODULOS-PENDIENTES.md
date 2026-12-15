# MODULOS-PENDIENTES.md — backlog de módulos del laboratorio

Estado: 2026-12-15 (lista inicial ordenada por el administrador). Un módulo
de esta lista NO existe todavía: empieza cuando alguien crea su carpeta en la
raíz con docs + oráculo, y se marca aquí cuando alcanza v1 usable.

## Método obligatorio para CUALQUIER técnica o módulo (los dos mundos)

Antes de escribir código de una técnica o módulo, investigar SIEMPRE:

1. **Cómo lo hacen los motores gráficos nuevos y maduros** (Unity, Unreal,
   Godot, Bevy, etc.): qué abstraen, qué garantizan, cómo expone el usuario
   el control.
2. **Cómo se hacía en épocas de hardware limitado** (8/16-bit, PS1/PS2/GCN,
   juegos de la era 256 colores): qué trucos usaban, qué recortaban y por qué
   el resultado era convincente con coste conocido.
3. **Determinar la fusión de ambos**: quedarse con lo mejor de cada mundo —
   la comodidad y las garantías del motor moderno, el coste acotado y la
   estética de la era limitada. La fusión se escribe en el doc del módulo
   (qué se toma de cada lado y por qué) ANTES de programar.

## Requisitos transversales de TODOS los módulos

- **Fáciles de usar en la práctica**: idealmente solo invocando sus
  funciones (init / alta de entidades / tick por frame / shutdown).
- **PARAMETRIZADOS**: se pueda modular intensidad, modo y uso (escalones de
  calidad, estilos, presupuestos), no soluciones de todo o nada.
- **Si puede funcionar en 2D y 3D, mejor**: núcleo único con dos salidas —
  el camino demostrado por rlight (core reciclable + componentes delgados
  2D/3D). Un módulo que nace mono-plano se diseña igualmente con su lógica
  central separada de la salida, para que el 2D no cueste reescribirlo.
- **Autocontenidos en su carpeta, pero pueden LLAMAR a otros módulos**: un
  módulo vive en su carpeta con todo dentro (nada de archivos sueltos en la
  raíz), y si lo necesita — la UI pide iluminación, las animaciones piden
  físicas — invoca al otro módulo por su API pública, con la dependencia
  declarada en su doc. Nunca se copia el código interno del otro módulo: se
  llama.
- **Siempre se trabaja en MAIN, no en ramas separadas.** El territorio es la
  carpeta del módulo propio: nadie toca la carpeta de otro; los commits son
  por unidad verde y el oráculo de cada módulo protege su carpeta.
- **No se salta de módulo hasta que el actual esté COMPLETAMENTE terminado y
  en el mejor estado posible.** No se apresura ni se prioriza hacer más
  módulos: se prioriza la madurez de cada uno. "Terminado" significa demo
  sólida, oráculo en verde, parametrización probada y doc al día — no
  "compila y ya". Un módulo maduro vale más que tres a medias.
- Con demo ejecutable y oráculo objetivo desde la primera unidad.
- **Nada se construye desde 0 si no es necesario — pero tampoco se pega
  nada entero**: los módulos, librerías y referencias de Internet se
  ANALIZAN: se toma lo bueno y se desecha lo malo. La decisión es por CAPAS:
  donde el conocimiento es universal o el problema ya está resuelto y maduro
  (fórmulas, algoritmos, una librería de físicas), se integra la solución
  existente en vez de reimplementarla; donde el valor está en la adaptación
  (que hable con raylib, que sea parametrizable, que encaje en la API del
  módulo), esa capa fina y amigable se construye aquí. El objetivo son
  módulos **reutilizables, fáciles de implementar y fáciles de modular** —
  no algo único desde 0 ni un empaste de piezas ajenas. Anota en el doc del
  módulo qué se adoptó, de dónde, qué se descartó y por qué.
- **Bases existentes**: muchos de estos módulos están medio hechos o tienen
  una base en otros repos del administrador. Hay PERMISO de revisarlos
  (extraer lecciones, ver qué falló) pero NUNCA de copiarlos tal cual:
  están defectuosos o no cumplieron las expectativas. Lo que se reuse es
  idea, no código.

---

## Reparto de módulos por rol (orden admin, 2026-12-15)

Dos listas disjuntas: ALFA toma lo **perceptivo** (lo que se ve, se oye y se
genera), BRAVO toma lo **interactivo** (lo que se toca, se guarda y se
coordina). Con la regla de llamadas entre módulos, los cruces entre ambas
listas se resuelven invocando la API pública del otro — no duplicando.

### Lista ALFA (10 módulos) — de fácil/primordial a difícil/complejo

1. **Telemetría (14)** — la más pequeña y la que sirve a todos: ver datos en
   tiempo real de cualquier función. Se hace primero y el resto la consume.
2. **Audio (16)** — raylib trae audio maduro; aquí solo la capa fina de
   adaptación y parametrización (mezcla, volúmenes, buses).
3. **Post-proceso (18)** — se apoya en shaders ya existentes de raylib;
   parametrizar intensidad y encadenar efectos.
4. **Cámara (3)** — media: animaciones, shakes, cambios de plano; lógica
   propia pero sin infraestructura pesada.
5. **Partículas (1)** — compleja: todo tipo de partículas, 2D y 3D,
   cualquier estilo (volumétrico, estilizado).
6. **IA (11)** — media-alta: funciones genéricas para IA amiga o enemiga,
   muchos patrones que decidir.
7. **Deformación dinámica de mallas y materiales (19)** — alta: de
   deformaciones simples (abolladuras, doblar/torcer) a cuerpos blandos; se
   apoya en Físicas (8) por API para el comportamiento en colisiones.
8. **Texturas / decals y pegatinas (5)** — alta: proyección de un PNG sobre
   cualquier superficie, deformación, controles amigables.
9. **Representación 3D (7)** — alta: convertir imágenes y datos de un lugar
   (heightmaps, rutas, datos crudos) en escenas 3D.
10. **Generación Procedural y Determinismo (9)** — la más abierta y difícil:
    se hace última, cuando ya existe infraestructura que alimentar.

### Lista BRAVO (9 módulos) — de fácil/primordial a difícil/complejo

1. **Guardado de datos (13)** — la más pequeña y primordial: configs y datos
   globales; se hace primero y Configuración se apoya en ella.
2. **Input (12)** — pequeña y primordial: conectar señales binarias y
   analógicas a cualquier proyecto.
3. **Eventos (10)** — pequeña y base: "si X ocurre, ejecutar Y"; la usan
   todos los demás módulos.
4. **Configuración (17)** — se apoya en Guardado; su API depende de la 1.
5. **UI 2D/3D con fuentes incluidas (4)** — media: el motor de interfaz más
   amigable que los cuadrados planos de raylib, con animaciones y fuentes.
6. **Animaciones .VRM/.VRMA (2)** — media-alta: cargar modelos y reproducir
   animaciones correctamente (carga + retargeting).
7. **Red y NetCode (15)** — alta: transferencia estable y segura entre
   proyectos; muchas decisiones de protocolo.
8. **Físicas (8)** — alta: integración de un motor maduro (estilo Bullet)
   con capa fina amigable, de gravedad básica a ragdolls y vehículos.
9. **Carga y Descarga de 3D (6)** — la más compleja: LOD global, culling de
   cámara, troceado de mallas enormes; se hace última porque coordina a
   Representación 3D, Partículas y el resto del render.

El orden dentro de cada lista es **obligatorio en secuencia pero no en
calendario**: se avanza de arriba hacia abajo y NO se salta al siguiente
módulo hasta que el actual esté completamente terminado y maduro (regla de
madurez). Los cruces con la otra lista se resuelven por API pública.

## 1. Motor de Partículas

Debe manejar **todo tipo de partículas, de cualquier forma, para 2D y 3D**:
simular niebla, lluvia, humo, disparos de perdigones, decoraciones — servir
para cualquier cosa y cualquier estilo, sea **volumétrico, estilizado, etc.**

- Investigación moderna: sistemas de partículas por módulos/emisores
  (Niagara de Unreal, VFX Graph de Unity — grafos de comportamiento,
  GPU/CPU), emisores con curvas de vida/velocidad/color.
- Investigación de época: sprites de partículas de Quake/Doom (puntos que
  no colisionan), billboards con blending aditivo, partículas como lenguaje
  visual barato (chispas, sangre, humo de 8 sprites).
- Pista de fusión: grafo de comportamiento parametrizable (moderno) sobre
  billboards/sprites baratos con presupuesto fijo de partículas (época).

## 2. Motor de Animaciones

Un poco más simple: un motor que permita **cargar modelos .VRM y reproducir
animaciones .VRMA correctamente** (carga, esqueleto, blending de clips,
transiciones limpias).

- Investigación moderna: cómo Godot/Unity importan VRM (mapeo de huesos
  humanoides, retarget), mezcla de clips y máquinas de estados de animación.
- Investigación de época: presupuesto de huesos por personaje de PS2/GCN
  (skinning por vértices, LOD de esqueleto).
- Pista de fusión: importación correcta y completa (moderno) + coste por
  frame acotado y declinable por calidad (época).

## 3. Motor de Cámara

Módulo que permita **alterar las propiedades de la cámara**: crear animaciones
dinámicas, cambio de planos, shakes, movimientos fluidos y no mecánicos,
motion blur, modo de toma en mano (handheld), varios tipos de cámara y
ángulos, etc.

- Investigación moderna: Cinemachine (Unity) — brains/virtual cameras,
  ruido de handheld, impulso de shake, blending entre tomas.
- Investigación de época: cámara de Resident Evil (planos fijos), sacudidas
  por tabla en juegos de la era, motion blur falso por acumulación de frames
  de PS2.
- Pista de fusión: tomas virtuales con blending (moderno) + ruido y shake
  por tablas baratas (época); motion blur opcional parametrizado.

## 4. Motor de UI

Interfaz de usuario dinámica. Raylib por defecto solo permite cuadrados y UIs
planas: se necesita un sistema que cree **UIs 2D y 3D más amigables y
optimizadas, con animaciones, juegos de perspectivas y transiciones entre
planos**. **Las FUENTES van incluidas aquí** (carga de tipografías, layout de
texto, recortes y localización de cadenas — no es un módulo aparte).

- Investigación moderna: modo inmediato vs retenido (Dear ImGui vs sistemas
  de layout), UI 3D en el mundo (world-space canvases), animación por
  curvas/easing.
- Investigación de época: UIs de PS2 (elementos con perspectiva falsa,
  transiciones por desplazamiento de capas), atlases y 9-slice.
- Pista de fusión: 9-slice + atlases + easing barato (época) con jerarquía
  y world-space 3D (moderno).

## 5. Motor de Texturas (decal/pegatinas)

Permita **importar una textura y representarla en cualquier morfología y
guardarla**. Ejemplo: un usuario toma un PNG y lo pega en un cubo, pone
infinidad de sus fotos como pegatinas, altera su tamaño (anchura y altura),
y si sobresale, deformar el PNG, etc. Los controles deben ser amigables y el
objeto debe poder **rotarse con el mouse**.

- Investigación moderna: decals proyectados, UV editing interactivo,
  persistencia de transformaciones por decal.
- Investigación de época: quads aditivos/multiplicativos sobre superficies
  (graffiti de la era, balazos de Duke 3D), texturas en atlas.
- Pista de fusión: decals como entidades con transform editables en vivo
  (moderno) rasterizadas con el coste de la época; persistencia en disco.

## 6. Motor de Carga y Descarga de 3D

Optimizaciones de entorno 3D: **ajustes globales de LOD, no representar lo
que no está en cámara, romper mallas enormes en secciones** para optimizar
su carga y descarga, etc.

- Investigación moderna: streaming de celdas, occlusion culling (portal/
  PVS moderno, GPU occlusion), instancing, LOD continuo.
- Investigación de época: PVS/portales de Quake, sectores de Build engine,
  LOD por distancia de PS2, carga por zonas con pantalla de transición.
- Pista de fusión: celdas/portales precalculados (época) con LOD e
  instancing parametrizables (moderno); mallas partidas en secciones
  descargables.

## 7. Motor de Representación 3D

Que **con una imagen + datos de un lugar se represente en 3D en raylib**:
heightmaps, rutas, datos crudos, etc.

- Investigación moderna: importadores de DEM/heightmap, splatting de
  terrenos, conversión de rutas (GPX) a splines 3D.
- Investigación de época: heightmaps de voxel (Comanche), terreno por
  rejilla con LOD geomórfico, rutas por curvas Catmull-Rom baratas.
- Pista de fusión: entrada flexible (imagen + datos crudos) con generación
  parametrizable y coste de malla declarado.

## 8. Motor de Físicas

Físicas **globales y específicas**. Puede ser una reimplementación de
motores ya hechos (Xphysics, Bullet y demás) adaptada a un entorno más
amigable y optimizado. Simular desde físicas básicas (una bola en una rampa
baja; gravedad general) hasta complejas: **disparos, ragdolls, física de
vehículos, física de entorno**. **No tiene que ser necesariamente
hiperrealista, solo tener coherencia.**

- Investigación moderna: Bullet/Jolt/Box2D (integración, broadphase,
  solvers), cómo exponen substepping y capas de colisión.
- Investigación de época: físicas falsas pero coherentes de la era
  (vehículos arcade con curvas, ragdolls por Verlet de Hitman/GTA era).
- Pista de fusión: solver propio simple y parametrizable con verlet/
  restricciones baratas (época) + estructura de broadphase/capas seria
  (moderna). La coherencia manda sobre el realismo.

## 9. Motor de Generación Procedural y Determinismo

Que sirva en 3D y 2D, **sin aplicación propia**: el día que se quiera
generar algo proceduralmente, solo se activa el módulo (ruido, semillas,
generación determinista y reproducible).

- Investigación moderna: noise functions (simplex/open simplex), generación
  por grafos (Wave Function Collapse), PCG de River Road, streams
  deterministas por semilla.
- Investigación de época: generación de mazos/dungeons de Rogue, tablas
  deterministas, PRNGs ligeros (xorshift/PCG) que caben en consola de la
  época.
- Pista de fusión: PRNG determinista multi-plataforma + primitivas de ruido
  y generación componibles; mismo resultado en 2D y 3D con la misma semilla.

## 10. Motor de Eventos

Un **detector de "si X ocurre, ejecutar Y"**: un módulo de uso frecuente
para determinar el inicio y fin de un estado, proceso o evento en general
(condiciones, transiciones, prioridades, acción por defecto).

- Investigación moderna: event buses, máquinas de estados finitos/jerárquicas
  y behavior trees; how engines debounce/throttle events.
- Investigación de época: los desencadenadores (triggers) de Doom/Quake y
  las máquinas de estados de scripting de la era, con presupuesto fijo.
- Pista de fusión: bus de eventos con triggers declarativos y acción por
  defecto, evaluado en un punto fijo del frame (coste O(pendientes)).

## 11. Módulo de IA

**Funciones básicas y genéricas** que puedan servir para IA amiga o enemiga
en cualquier tipo de juego: percepción simple, máquinas de estados /
behavior trees, persecución/huida/errar, decisión por prioridades — piezas
componibles, no un cerebro monolítico.

- Evidencia: ShakoTan necesita rival IA (rival.c, enemyai propios
  re-implementados por juego); open-aurum porteó enemyai.c; rlight dejó el
  suelo "jugable" via RL3D_Sample (IA que ve la luz).
- Dos mundos: behavior trees/navmesh modernos x waypoints y campos de la era
  → presupuesto de IA por frame parametrizable; funciona en 2D (rejilla) y
  3D (volumen) con el mismo núcleo de decisión.

## 12. Motor de Input

**Funciones genéricas que permitan conectar señales de entrada — binarias o
analógicas — a un proyecto**: una capa con acciones remapeables, dead zones,
gestos y eventos, agnóstica de plataforma (PC/Android/X11).

- Evidencia: el teclado falló en el dispositivo Android de Musi (sin
  detalle); la entrada XTEST de LaneTK es intermitente; ShakoTan y Musi
  tienen input propio cada uno.
- Dos mundos: remapeo por base de datos (SDL/Gamepad API moderno) x tablas
  fijas de la era → perfiles por plataforma; 2D y 3D consumen la misma capa.

## 13. Motor de Guardado de datos

Para **guardar configuraciones y datos globales**: clave-valor y bloques
versionados, integridad (checksum), migración entre versiones, atómico (no
corromper al cortarse la luz).

- Evidencia: open-aurum porteó save.c a fondo (checkSaveFile, decapData,
  LZMA); ShakoTan persiste campeonatos y economía; todo juego re-inventa su
  config.ini.
- Dos mundos: esquemas versionados modernos x bloques fijos y checksums de
  los saves de consola → formato binario compacto + migraciones.

## 14. Motor de Telemetría

Que pueda **ver los datos en tiempo real de cualquier función de un
proyecto**: instrumentación ligera (hooks de tiempo/contadores), overlay con
desglose en ms, presupuestos, y modo captura determinista para oráculos.

- Evidencia: cuatro implementaciones del mismo concepto — tablón F1/F2/F3 de
  rlight, árbitro de bench+soak de LaneTK, diag.c de Musi, telemetría de
  open-aurum (STATS por stderr).
- Dos mundos: profilers modernos (traces, jerarquías) x contador de frames
  de la era → overlay barato, hooks fijos, agnóstico 2D/3D (vive fuera del
  render).

## 15. Motor de Red y NetCode

Módulo genérico que pueda **transferir datos de manera estable y segura
entre proyectos**: transporte fiable con reconexión, integridad,
sincronización por eventos y sesiones deterministas (lockstep: misma semilla
+ mismos inputs = mismo estado). Construido sobre el módulo 9 y el 13.

- Evidencia: open-aurum porta el protocolo de red del juego original pero
  con el bloque de red OMITIDO en decenas de unidades (setSendSaveData,
  makeDataPacket, handleReadData ya esperan un transporte).
- Dos mundos: replicación de estado moderna x lockstep determinista de la
  era → transporte intercambiable (loopback primero, red después).

## 16. Motor de Audio

Reproducción/mezcla/síntesis: decoders robustos por formato, mezclador con
canales, música por rotación, SFX, y **espacialización 2D (pan) y 3D
(posicional con distancia/oclusión)**.

- Evidencia: Musi perdió la prueba en dispositivo por el extractor de audio
  (`n_in=0` ANTES del codec); ShakoTan rota música y avisa "suena X";
  open-aurum porteó audio.c con hooks. Es el sistema que más veces ha
  frenado una entrega.
- Dos mundos: FMOD/Wwise (moderno: buses, ducking) x tracker/sequencer de la
  era (MOD/XM, sample rates fijos) → buses parametrizables con coste de
  mezcla fijo por frame.

## 17. Motor de Configuración

Config con esquema validado, defaults derivados, recarga en caliente y
compartida entre piezas de un mismo proyecto.

- Evidencia: el ecosistema Lane ya lo demostró: lib.config con schema,
  hot-reload E2E en barra/launcher/greeter, L2 (schema compartido +
  validación). Es la pieza que más veces se re-implementó mal en otros
  repos.
- Dos mundos: schema + validación moderna x INI/plano de la era → API de
  lectura O(1) + watcher de cambios. Se apoya en el módulo 13 (guardado)
  para persistir lo que el usuario cambia.

## 18. Motor de Post-proceso

Cadena de efectos de pantalla parametrizable: paleta/cuantización, dither
ordenado, CRT/scanlines, viñeta, toon — el "look retro" como capa, no como
código repartido por el juego.

- Evidencia: el pipeline toon de ShakoTan se descartó por no convencer
  (lección: la estilización aislada falla); rlight ya cuantiza y hace bloom
  dentro de su campo; Lane usa paletas de 14 temas recoloreables en caliente.
- Dos mundos: post-stack moderno (passes, LUTs) x la paleta de 256 colores
  y el dither de la era → cada efecto con su coste medido y apagable.

## 19. Motor de Deformación Dinámica de Mallas y Materiales

Sistema que deforma mallas en tiempo real y define la naturaleza del
material: **rígido o blando, con su comportamiento ante colisiones**. Un
material se declara con parámetros (rígido/blando, rigidez, recuperación,
deformación plástica o elástica) y el motor decide cómo responde la malla:
una chapa metálica se abolla y queda abollada, una goma se dobla y vuelve,
un cristal se quiebra.

- Alcance: deformación por impacto (abolladuras, marcas), deformación
  estilizada (doblar, torcer, aplastar, squash & stretch), viento y fuerzas
  ambientales sobre tejidos/banderas/vegetación, morph targets, y cuerpos
  blandos (soft body) cuando el material lo pida. Para 2D y 3D cuando se
  pueda (una malla 2D también se dobla: sprites con huesos, planos que se
  comban).
- Relación con Físicas (8): **módulo aparte, que colabora por API pública**.
  La deformación no nace solo de colisiones (viento, estilizado, morphs no
  tienen física de por medio), y "rígido o blando" es una propiedad del
  material que se declara AQUÍ. Al detectar una colisión, este módulo
  pregunta su resultado al módulo de Físicas (impulso, punto de contacto)
  por su API y aplica la deformación que corresponda — igual que la UI
  llama a iluminación. Los motores maduros también lo separan: solver de
  física por un lado, sistema de deformación de mallas por otro.
- Investigación moderna: position-based dynamics y solvers de soft body
  (Bullet soft body, XPBD), vertex shaders de deformación, skinning y morph
  targets de los motores actuales, cómo declaran materiales (surface types
  de los shooters: metal, madera, carne).
- Investigación de época: trucos de la era con hardware limitado —
  deformaciones precalculadas, tablas de vértices, el squash de los sprites,
  Mode 7 y distorsiones de plano, el "wobble" de los juegos de N64/PSX.
- Pista de fusión: materiales declarados con parámetros (no código por
  caso), deformación barata en shaders cuando se pueda y en CPU cuando haga
  falta, con coste medido; lo universal de los soft bodies se integra, la
  capa fina de adaptación a raylib y la parametrización se construyen aquí.

---

## Propuestas del COORD — PENDIENTES de visto bueno del admin

Ninguna abierta: Audio, Configuración y Post-proceso fueron aprobadas y
promovidas a la lista oficial como módulos 16, 17 y 18 (2026-12-15).
Mecanismo: cuando el análisis del ecosistema detecte otro sistema repetido
o fallido, se anota AQUÍ como propuesta con su evidencia; un agente solo
puede trabajarlo tras el visto bueno del admin, que lo promueve a módulo
oficial.

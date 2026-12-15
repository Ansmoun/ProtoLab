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
- **Autocontenidos**: una carpeta en la raíz con todo dentro; nada de
  archivos sueltos en la raíz; sin dependencias entre módulos.
- Con demo ejecutable y oráculo objetivo desde la primera unidad.
- **Bases existentes**: muchos de estos módulos están medio hechos o tienen
  una base en otros repos del administrador. Hay PERMISO de revisarlos
  (extraer lecciones, ver qué falló) pero NUNCA de copiarlos tal cual:
  están defectuosos o no cumplieron las expectativas. Lo que se reuse es
  idea, no código.

---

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
planos**.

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

---

## Propuestas del COORD (2026-12-15) — PENDIENTES de visto bueno del admin

Analizados los 10 repos del ecosistema, estos sistemas se repiten (o fallan)
una y otra vez en los proyectos. Se proponen como módulos del laboratorio;
ENTRAN A LA LISTA OFICIAL solo cuando el admin los apruebe.

### P1. Motor de Audio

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

### P2. Motor de Input unificado

Teclado, mouse, touch, gamepad: una sola capa con remapeo, dead zones,
gestos y eventos; agnóstica de plataforma (PC/Android/X11).

- Evidencia: el teclado falló en el dispositivo Android de Musi (sin
  detalle); la entrada XTEST de LaneTK es intermitente ("no usar como
  prueba"); ShakoTan tiene input.c propio y Musi platform_input.c.
- Dos mundos: SDL/Gamepad API (moderno: remapeo por base de datos) x
  controles por tabla fija de la era → capa única parametrizable con
  perfiles por plataforma y modo (2D y 3D consumen la misma capa).

### P3. Motor de IA y Navegación

Comportamiento (máquinas de estados / behavior trees) + pathfinding
(A*, navmesh, flow fields) para rivales y NPCs, en 2D (rejilla) y 3D (malla
de navegación).

- Evidencia: ShakoTan necesita rival IA para el Segmento Cero (rival.c,
  rival_car.c, ghost_fx.c); open-aurum tiene enemyai.c completo; rlight ya
  dejó el suelo "jugable" via RL3D_Sample (IA que ve la luz).
- Dos mundos: navmesh + behavior trees modernos x waypoints/campos de
  densidad de la era → presupuesto de IA por frame parametrizable.

### P4. Motor de Guardado y Serialización determinista

Guardar/cargar estado de forma determinista y versionada: esquemas,
migraciones entre versiones, integridad, y replay (misma semilla + mismos
inputs = misma partida).

- Evidencia: open-aurum porteó save.c a fondo (save0/1/2, checkSaveFile,
  decapData, LZMA, packets); ShakoTan tiene campeonatos y economía que
  persistir; el módulo 9 (determinismo) es su mitad "generadora", este es su
  mitad "persistente".
- Dos mundos: esquemas versionados modernos x bloques fijos y checksums de
  la era (los saves de consola) → formato binario compacto + migraciones.

### P5. Motor de Configuración con hot-reload

Config con esquema validado, defaults derivados, recarga en caliente y
compartida entre piezas de un mismo proyecto.

- Evidencia: el ecosistema Lane ya lo demostró: lib.config con schema,
  hot-reload E2E en barra/launcher/greeter, L2 (schema compartido +
  validación). Es la pieza que más veces se re-implementó mal en otros
  repos.
- Dos mundos: schema + validación moderna x INI/plano de la era → API de
  lectura O(1) + watcher de cambios.

### P6. Motor de Texto, Fuentes y Localización

Layout de texto dinámico (envoltura, escalado, recortes), fuentes por rol,
y localización (claves KEY_STR, fuentes por idioma incl. no-latinas).

- Evidencia: ShakoTan corre con strings coreanas del binario original
  (KEY_STR_1894...); LaneTK tuvo que resolver layouts de texto dinámicos
  (K3) y el tablón de rlight se recortaba hasta que se midió con
  MeasureText; Musi lleva text.c y fuentes por rol.
- Dos mundos: shaping moderno (harfbuzz) x fuentes bitmap de la era →
  atlases generados, layout parametrizable, billboards de texto en 3D.

### P7. Motor de Post-proceso y Estilización

Cadena de efectos de pantalla parametrizable: paleta/cuantización, dither
ordenado, CRT/scanlines, viñeta, toon — el "look retro" como capa, no como
código repartido por el juego.

- Evidencia: el pipeline toon de ShakoTan se descartó por no convencer
  (lección: la estilización aislada falla); rlight ya cuantiza y hace bloom
  dentro de su campo; Lane usa paletas de 14 temas recoloreables en caliente.
- Dos mundos: post-stack moderno (passes, LUTs) x la paleta de 256 colores
  y el dither de la era → cada efecto con su coste medido y apagable.

### P8. Motor de Telemetría y Bench

El tablón que todo demo del laboratorio reinventa: overlay con FPS, desglose
por subsistema en ms, presupuestos, contadores y capturas deterministas
para oráculos.

- Evidencia: F1/F2/F3 de rlight, el árbitro de bench+soak con presupuesto
  duro de LaneTK, diag.c y las variables MUSI_* de Musi — cuatro
  implementaciones del mismo concepto.
- Dos mundos: profilers modernos (traces, jerarquías) x el contador de
  frames de la era → overlay barato, hooks de tiempo fijos, modo captura
  determinista para los goldens.

### P9. Motor de Red y Sesiones deterministas

Multijugador/local-net con estado determinista: lockstep, sincronización
por eventos, reconexión — construido SOBRE el módulo 9 (determinismo) y P4
(guardado/replay).

- Evidencia: open-aurum porta el protocolo de red del juego original pero
  con el bloque de red OMITIDO en decenas de unidades (setSendSaveData,
  makeDataPacket, handleReadData ya esperan un transporte); es el subsistema
  postergado más grande que queda.
- Dos mundos: replicación de estado moderna x lockstep determinista de la
  era (misma semilla, mismos inputs) → transporte intercambiable
  (local/loopback primero, red después).

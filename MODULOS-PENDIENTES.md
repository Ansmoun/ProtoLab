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

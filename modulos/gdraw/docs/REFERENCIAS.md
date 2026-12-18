# gdraw — REFERENCIAS (puerta 1, ficha de creación del catálogo §6.10)

Qué se toma de cada ficha del cuartel y qué se descarta. Se adopta
CONCEPTO, jamás código (GPL de id: lectura-concepto únicamente).

## Godot — `alfa-G3-arquitectura-editor.md` (MIT)

- **ADOPTA — debug shapes como módulo transversal del editor**: Godot
  trata los gizmos/formas de depuración como capa separada del renderer
  del juego (herramienta, nunca en el camino del juego — roadmap §4.1).
  En gdraw: cola de primitivas que el juego rellena y un consumidor
  (editor/demo) lee; gdraw NO renderiza.
- **ADOPTA (concepto) — formas canónicas derivadas a líneas por el
  consumidor**: los gizmos de Godot dibujan AABB/OBB/esferas como aristas
  generadas de la forma canónica, no como mallas. En gdraw la cola guarda
  UNA prim canónica por forma (AABB/OBB = 12 aristas al consumir, esfera =
  3 círculos con `segmentos` lados); la expansión a líneas es del
  consumidor, no de la cola.
- **DESCARTA** — undo/redo, importadores y debugger remoto: masa del
  editor, fuera del módulo.

## Godot — `bravo-G13-main-iteration.md` (MIT)

- **ADOPTA — el draw de colliders de debug como FASE del main loop con
  vida de un frame**: en la iteración de Godot el debug se recolecta y
  consume dentro del frame. En gdraw: BeginFrame limpia la cola
  instantánea; nada sobrevive al frame salvo lo marcado persistente.
- **DESCARTA** — fixed_fps/movie writer: fuera de alcance.

## id Tech 4 — `alfa-T7-frame-memory.md` (GPL-2, concepto)

- **ADOPTA — memoria desechable por frame y presupuesto POR FRAME**
  (misma lección que gbatch): la cola es un pool estático que se
  reinicia en BeginFrame; las stats también. La lección de la jornada
  perdida de OMEGA (presupuesto acumulado en su gbatch) está aplicada
  desde el diseño.
- **DESCARTA** — cadena de bloques con highwater por SMP: single-hilo.

## bgfx — `alfa-B4-transitorios.md` (BSD-2)

- **ADOPTA — primitivas de debug como TRANSITORIOS con pool fijo y
  aviso de agotamiento**: los transient buffers de bgfx son memoria del
  frame con `getAvailTransient*` y crecimiento acotado. En gdraw: pool
  fijo de primitivas; cuando se llena, `Add` devuelve error como valor
  y la stat `dropped` lo cuenta — jamás overflow silencioso.
- **ADOPTA — persistencia explícita como excepción**: en bgfx lo
  transitorio muere al terminar el frame; lo durable es recurso aparte.
  En gdraw (techo de la ficha): prims instantáneas mueren en
  BeginFrame; las PERSISTENTES sobreviven hasta que se borran por id
  (dos colas, un recorrido).

## handmade-hero — `bravo-H2-replay-determinismo.md` (MIT, concepto)

- **ADOPTA — determinismo total de la cola**: el orden de la cola es el
  orden de inserción (sin sort, sin hashes); la salida es función pura
  de la secuencia de Adds. Goldens byte a byte y gemelas ×2.
- **ADOPTA — contadores acumulativos FUERA del golden** (lección del
  apagón): solo orden + contenido de prims entra en la golden.

## Descartes transversales

- **Profundidad debug (techo)**: el orden por profundidad de las prims
  es decisión del consumidor al renderizar; gdraw lleva el flag de
  documento pero NO ordena (mínimo honesto de esta unidad; el flag
  `depthTest` viaja con la prim para el consumidor).
- Texto con fuente real: eso es gfont (F3); el texto flotante de gdraw
  guarda el string y posición, y lo dibuja quien consuma la cola.
- Timers de GPU / muestreo: fuera de presupuesto del Celeron 847.

# gdemo — REFERENCIAS (puerta 1, ficha de creación catálogo §6.10 #10)

Qué se estudia, qué se adopta y qué se descarta. Fichas del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) y módulos de la
casa que ya resolvieron piezas contiguas.

## Fichas del cuartel

### Defold — bravo-D8 (bucle principal del engine)

- **ADOPTA**: el orden de fases del frame es una especificación explícita
  y visible; gdemo ejecutará `init → steps → shutdown` en ese orden, sin
  hidden phase transitions.
- **ADOPTA**: el timestep fijo con clamp acota la espiral de la muerte;
  gdemo no inventa tiempo de muro y cada escena declara su número de steps.
- **DESCARTA**: la monotonía de subsistemas en una sola función y la lógica
  de iconificado del sistema operativo; gdemo es framework de escenas, no
  shell de plataforma.

### Godot — bravo-G13 (Main::iteration)

- **ADOPTA**: separación determinista entre pasos de simulación y presentación;
  la traza de gdemo registra steps lógicos antes de cualquier captura.
- **ADOPTA**: el exceso de steps se cuenta honestamente en las estadísticas,
  no se pierde silenciosamente.
- **DESCARTA**: singletons de motor y servicios concretos dentro del loop;
  gdemo sólo conoce la API pública de las escenas inyectadas.

### LÖVE — bravo-L1 (loop principal y API amable)

- **ADOPTA**: un loop por defecto reemplazable por callbacks y una demo
  embebida que demuestra la API sin assets externos.
- **ADOPTA**: módulos opcionales no deben crashear; callbacks nulos son no-op
  explícitos y quedan contados como tales.
- **DESCARTA**: boot, event pump y machinery de Lua; gdemo es C99 puro.

### id Tech 4 — alfa-T7 (memoria de frame y comandos del renderer)

- **ADOPTA COMO CONCEPTO (GPL-3)**: memoria temporal acotada por frame y
  mediciones front-end/back-end separadas; gdemo usa tablas fijas y stats
  por run, sin allocations en el path de execution.
- **DESCARTA**: la lista de comandos y el backend SMP obsoleto; no son
  necesarios para un framework headless deterministic.

### Handmade Hero — bravo-H2 (replay y determinismo)

- **ADOPTA**: misma estado inicial + misma secuencia de inputs = misma run
  bit a bit; gdemo compara dos ejecuciones desde `GDM_Init` con el mismo
  registro de escenas.
- **ADOPTA**: ningún reloj de muro, azar global u orden de hashes entra en la
  lógica; los callbacks reciben event/step/user explícitos.

## Módulos de la casa

- **gprofile**: productor de dumps de texto parseable; gdemo reuse el mismo
  contrato de traza determinista para exportar runs a profile headless.
- **gtest**: checks exactos, goldens byte a byte, fuzz y presupuestos duros.
- **gmem**: disciplina de tablas fijas y cero malloc en execution.

## Qué NO es gdemo

- No es un juego ni una demo vertical; es el framework que monta escenas de
  prueba compuestas.
- No crea ventanas, no posee raylib y no dibuja por sí mismo; `--shot` es
  ejecutado por la demo mediante un canvas inyectado.
- No lee archivos de configuración ocultos ni decide el orden de ejecución
  fuera del registro explícito.

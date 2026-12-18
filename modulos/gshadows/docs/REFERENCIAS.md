# gshadows — REFERENCIAS (puerta 1, ficha de creación catálogo §6.10 #11)

Qué se estudia, qué se adopta y qué se descarta. Fichas del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) y lecciones de la
jornada OMEGA.

## Fichas del cuartel

### id Tech 4 — alfa-T6 (sombras de volumen por stencil)

- **ADOPTA COMO CONCEPTO (GPL-3)**: la sombra es propiedad de la interacción
  entidad-luz; sólo superficies opacas generan depth casters y el volumen se
  recorta al frustum de la luz antes de proyectar.
- **ADOPTA**: el frustum de luz define el dominio de proyección y el coste se
  presupuesta por pasada, no por geometría infinita.
- **DESCARTA**: stencil volumes, z-fail y sus dos pasadas de culling; para
  C99/raylib el contrato elegido es shadow-map depth, no la técnica patentada.

### Godot — alfa-G1 (pipeline de render)

- **ADOPTA**: setup de sombras como pasada explícita antes del pase opaco y
  culling de casters por frustum de luz/cascada.
- **ADOPTA**: depth pre-pass y resolve como contrato separable; gshadows sólo
  produce el depth map, no dibuja la escena final.
- **DESCARTA**: RenderingDevice, barriers, SDFGI y pipelines GPU modernos.

### bgfx — alfa-B3 (pipeline de shaders)

- **ADOPTA**: shader/depth state como datos declarativos y metadata
  precalculada; la configuración de gshadows es un struct plano validado.
- **DESCARTA**: compilación offline multi-backend y contenedores propios.

### Handmade Hero — bravo-H2 (replay y determinismo)

- **ADOPTA**: misma geometría + misma configuración = mismo depth map byte a
  byte; no hay reloj, azar global ni orden dependent de punteros.

## Lecciones OMEGA (docs/LECCIONES-OMEGA-2026-12-18.md)

- La condición de sombra no puede invertirse: depth mayor que el caster =
  sombra; depth menor o igual = luz.
- El bias se prueba sobre una pendiente real, no sólo sobre un plano axis-aligned.
- El edge incremental debe guardar el AABB del padre en locales y usar el signo
  correcto de la derivada; gshadows evita el edge incremental y evalúa barycentric
  por pixel para simplificar la verificación.

## Módulos de la casa

- **glight**: vectores, normalización y evaluación determinista de luces.
- **gtest**: checks exactos, goldens, fuzz y GT_Budget.
- **gdemo**: framework de scenes compuestas para la demo `--auto`/`--shot`.

## Qué NO es gshadows

- No es stencil volume ni una implementación de las patentes históricos.
- No renderiza la escena, no gestiona cascadas y no usa GPU.
- No adopta código GPL; sólo conceptos de modelado y orden de pasadas.

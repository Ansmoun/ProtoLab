# gmesh — REFERENCIAS (puerta 1, ficha de creación del catálogo §6.10)

Qué se toma de cada ficha del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) y qué se descarta.
Todas zlib/MIT/Apache/BSD: se adopta CONCEPTO, jamás código.

## Filament — `alfa-F1-docs-materiales.md` (Apache-2.0)

- **ADOPTA — formatos de vértice declarativos**: el material declara los
  atributos que REQUIERE (pos/uv/normal...) y el backend materializa el
  layout. En gmesh: el formato es un campo de BITS (`GME_VF_*`) elegido
  por malla+LOD, y el stride se deriva de los bits — nunca un layout
  fijo inflado.
- **DESCARTA** — modelos PBR y featureLevel: GPU moderna, fuera del
  presupuesto del Celeron 847 (FILTRO 1 de la casa).

## bgfx — `alfa-B1-arquitectura-abstraccion.md` (BSD-2)

- **ADOPTA — recursos por handle/índice sobre arrays planos**: gmesh es
  una tabla plana de mallas + pools compartidos de vértices e índices
  con slices `[first, count)` — el mismo corte de bgfx sin generaciones
  (los ids de gmesh son índices invalidables con el contrato
  swap-with-last/destroy de la casa, documentado).
- **ADOPTA — stats honestas del recurso**: contadores de mallas vivas,
  vértices e índices servidos, cargas GLB.
- **DESCARTA** — vtable de 55 métodos y command buffer: gmesh NO toca la
  GPU; es el almacén de datos de malla que gbatch/representa3d
  consumen por punteros (capa de presentación aparte).

## id Tech 3/Quake — `alfa-T3-bsp-pvs.md`

- **ADOPTA (concepto) — datos de malla pre-empaquetados y listos para
  dibujar**: el BSP guarda vértices/aristas ya con formato propio del
  motor, sin reparse en frame. gmesh sigue la dirección opuesta e
  igualmente profesional: TODO el coste de parseo ocurre en la CARGA
  (`GME_LoadGLB`); en frame solo hay lectura de slices.
- **DESCARTA** — PVS/BSP propio: culling es de gbatch (F1 #5).

## Godot — `bravo-G2-recursos-import.md` (MIT)

- **ADOPTA (concepto) — importación como frontera de validación**: el
  importer valida TODO (bounds de accessors, strides, tipos de
  componente) antes de materializar el recurso; recurso malformado =
  error como valor, jamás estado corrupto. `GME_LoadGLB` valida cada
  campo del GLB antes de tocar los pools.
- **DESCARTA** — UID/caché por ruta/reimport en caliente: eso es
  gassets (ya existe); gmesh carga DESDE BYTES en memoria, sin disco
  ni rutas (el oráculo y la determinismo exigen entradas puras).

## Irrlicht — `alfa-I1-particulas.md` (zlib) — leída por el mismo cuartel

- **ADOPTA (contragolpe) — tope duro derivado del presupuesto**: como
  Irrlicht aplasta partículas para no pasar de 64k vértices, gmesh fija
  techos duros (65536 vértices, 131072 índices u16 compartidos) y los
  errores de agotamiento son valores (`GME_ERR_*`), no crashes.

## Handmade Hero — `bravo-H2-replay-determinismo.md`

- **ADOPTA — determinismo bit a bit y replay**: sin reloj en la lógica,
  slices y orden de asignación deterministas, goldens byte a byte del
  estado serializado y del binario de malla construida.

## Precedentes internos del repo (leídos antes de codificar)

- `modules/glight/` (U-1, BETA): patrón de módulo nuevo 2026 — núcleo
  sin malloc, oráculo gtest + fuzz espejo + goldens + GT_Budget.
- `Ansmoun/Central: ordenes/ProtoLab/LECCIONES-OMEGA-2026-12-18.md` — hallazgos ya descubiertos para
  gmesh y aplicados desde el diseño: el chunk JSON del GLB declara
  longitud CON padding; múltiples primitives = vértices re-basados por
  primitive; índices normalizados a u16 por diseño; `GME_Init/Shutdown`
  deben RESETear el builder (el estado no sobrevive al ciclo).
- `modules/gtest/` — el framework de verificación de la casa (checks,
  goldens, fuzz, presupuesto) que consume este módulo.

## Code-first / fast-fps (MIT) y neon_survivor (sin licencia detectada)

- **ADOPTA (concepto) — low-poly generado por código**: caras planas
  con color por cara, bordes biselados que captan luz y una pequeña
  kit de primitivas. En gmesh se materializa como `GME_KitBox` y
  `GME_KitOcta`, sin textures ni pipeline de assets.
- **ADOPTA (concepto) — merge estático por área y por sombra**: el
  nivel se agrupa en mallas mergeadas para reducir draws y vistas de
  sombra. `GME_KitMerge` hace la fusión determinista; la agrupación por
  área/sombra queda en el caller o en gbatch.
- **ADOPTA (concepto) — dos RNG**: layout determinista para colisión y
  paint libre para decoración. gmesh recibe `seed` por pieza; la
  separación de streams vive en procedural/caller.
- **DESCARTA — copiar Rust/Bevy**: el núcleo sigue siendo C99, sin
  malloc y con pools propios. neon_survivor no tiene licencia detectada:
  solo se usan conceptos, jamás código.

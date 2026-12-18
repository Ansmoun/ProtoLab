# gdraw — DISEÑO (puerta 2, catálogo §6.10 F0 #8)

Contrato verificable del módulo. El PORQUÉ vive en `docs/REFERENCIAS.md`;
la fuente de verdad de la API es `src/gdraw.h`. Escrito ANTES del código
de la unidad F0 (testamento v1.0: docs antes que código).

## Objetivo del roadmap (§6.10 F1)

"gdraw: líneas, AABBs, OBBs, esferas wireframe, texto flotante, con cola
limitada por presupuesto (0.3 ms)". El núcleo es C99 headless: emite
streams de vértices como DATOS; raylib es solo un backend consumidor
(F1, `gdraw_raylib.h`, fuera del oráculo).

## API pública (`src/gdraw.h`)

- Vida: `GD_Init(GDDraw* d)` — capacidades fijas por `-D`:
  `GD_MAX_PRIMS` 4096, `GD_MAX_TEXT` 256, `GD_TEXT_POOL` 8192,
  `GD_SPHERE_SEG` 12 (segmentos del círculo, compilables).
- Por frame: `GD_Begin(d)` (descarta el frame anterior; idempotente),
  `GD_End(d)` (sella los streams; idempotente por frame; se puede
  volver a Begin y seguir).
- Primitivas (todas devuelven 0 = ok | -1 = cola llena o argumento
  nulo; d NULL = -1):
  - `GD_Line(d, a[3], b[3], color)` — 1 segmento.
  - `GD_AABB(d, min[3], max[3], color)` — 12 aristas del cubo alineado.
  - `GD_OBB(d, centro[3], half[3], m[16], color)` — 12 aristas del
    cubo orientado (m = column-major, actúa v' = M·v, convención gmath).
  - `GD_Sphere(d, centro[3], radio, color)` — wireframe de 3 círculos
    máximos (XY, XZ, YZ) con `GD_SPHERE_SEG` segmentos cada uno; radio
    ≤ 0 se rechaza con -1.
  - `GD_Text(d, pos[3], texto, color)` — guarda el ancla y la cadena
    (copia al pool del frame; truncado a lo que quepa; NULL/vacío = -1).
- Consulta (solo lectura del último End): `GD_View(d, out)` llena
  `GDView` con streams contiguos: `lines[]/nLines` (2 verts por
  segmento), `aabb[]/nAabb` (24 verts), `obb[]/nObb` (24 verts),
  `sphere[]/nSphere` (3·SEG verts... 2·SEG por círculo ×3),
  `text[]/nText` (ancla + puntero a cadena + len + color).

Tipos: `GDColor` = uint32 RGBA (r en bits 24..16: 0xRRGGBBAA),
`GDVert{x,y,z,c}`, `GDTextItem{pos[3], color, off, len}` (off = offset
en el pool). Los valores float se copian TAL CUAL (sin transformar):
el núcleo no interpreta el espacio.

## Estructuras de datos

- `GDDraw` estático por parte del consumidor. Arrays fijos del frame:
  una cola de primitivas en orden de inserción y los streams de salida.
  CERO malloc tras Init (todo preasignado; el pool de texto es fijo).
- La expansión a vértices es EN LA PRIMITIVA (Add expande ya): End no
  hace trabajo geométrico, solo sella contadores. Así el presupuesto
  por primitiva es local y End es O(1).

## Máquina de estados del frame

1. `GD_Begin`: contadores a 0, pool de texto vacío (idempotente).
2. `GD_*`: valida argumentos (nulos, radio ≤ 0, cola llena), expande
   a vértices con tablas estáticas (cubos: 12 aristas; círculo:
   cos/sin de tabla generada con la fórmula del oráculo), escribe en
   los streams y sube contadores. Rechazo = -1 SIN efecto parcial.
3. `GD_End`: sella n (la vista copia contadores; siguientes Add tras
   End sin Begin siguen en el mismo frame y la vista queda stale hasta
   el próximo End — contrato: la vista es snapshot del último End).
4. Consultas solo LEEN.

## Códigos de error

-1 = d/argumentos nulos, radio ≤ 0, texto vacío, cola llena (nPrims ==
MAX_PRIMS) o pool de texto agotado (el texto que no cabe completo se
rechaza entero: sin cadenas cortadas). Fuera de rango de segmentos no
existe (SEG es constante de compilación). Begin/End NULL-safe.

## Límites y presupuesto

- 4096 primitivas, 256 textos, 8192 chars de texto por frame (-D).
- Peor caso de vértices: 4096 esferas = 4096·3·12·... NO cabe: los
  streams tienen capacidad fija (MAX_VERTS = MAX_PRIMS·24 + esferas
  aparte: 6·SEG verts por esfera ×72); si un stream se llena, la
  primitiva se rechaza con -1 (sin overflow jamás: verificado en fuzz).
- Presupuesto (roadmap: cola ≤ 0.3 ms): Begin + 2000 Adds mezclados +
  End ≤ 0.30 ms, medido con GT_Budget (-O2, 2000 muestras, fecha en
  ESTADO.md). Bajo sanitizers el límite corre ×4 (instrumentación).

## Determinismo

- Misma secuencia de llamadas = mismos streams byte a byte (gemelos
  memcmp + golden binario del digest del frame).
- Tabla de círculo: `c[i] = cos(2π·i/SEG)`, `s[i] = sin(2π·i/SEG)` con
  SEG=12, precalculada una vez en Init con la MISMA fórmula que repite
  el oráculo (comparación exacta bit a bit).
- Prohibido `-ffast-math` (rompe IEEE-754 y el replay).

## Compile-out

`-DGD_DISABLED`: stubs vacíos que devuelven -1/0 según firma; la demo y
el ghost test compilan igual (la casa: build final sin debug draw).

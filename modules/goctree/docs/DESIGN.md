# goctree — DISEÑO (puerta 2, catálogo §6.10 F0 #10)

Contrato verificable del módulo. El PORQUÉ vive en `docs/REFERENCIAS.md`;
la fuente de verdad de la API es `src/goctree.h`. Escrito ANTES del
código de la unidad F0 (testamento: docs antes que código).

## Objetivo del roadmap (§6.10)

"goctree: aceleración espacial para queries y culling (gworld tiene
grid plano)". Presupuesto del catálogo: gworld+goctree ≤ 0.50 ms con
4096 entidades y 1000 queries/frame (F1, integración). F0: octree
estático C99 headless con queries de punto y AABB.

## API pública (`src/goctree.h`)

- Tipos: `GOTPoint{id int32, x,y,z float}` (id lo pone el consumidor;
  el árbol NO reordena ids, solo los devuelve ordenados), `GOTAabb{
  minx,miny,minz,maxx,maxy,maxz}`.
- Vida:
  - `GOT_Init(GOTree* t)` — capacidades fijas por `-D`:
    `GOT_MAX_POINTS` 4096, `GOT_MAX_NODES` 2*4096 (8 hijos por nodo,
    puntero-compacto), `GOT_MAX_DEPTH` 8.
  - `GOT_Build(t, const GOTPoint* pts, uint32_t n) → 0 | -1` (t o pts
    NULL, n > GOT_MAX_POINTS, extents degenerados NO son error: raíz
    hoja). Construye el árbol completo: copia los puntos al array
    interno, crea la raíz con extents de TODOS los puntos, parte por
    el eje mayor hasta `GOT_MAX_DEPTH` o ≤ 2 puntos por hoja.
- Queries (const, solo leen el último Build):
  - `GOT_QueryPoint(t, x, y, z, radio, idsOut, cap) → n | -1`: puntos a
    distancia² ≤ radio² del centro (esfera); resultados ASC por id.
  - `GOT_QueryAabb(t, const GOTAabb*, idsOut, cap) → n | -1`: puntos
    dentro del AABB (cerrado); ASC por id.
  - `GOT_RayAabb(t, orig[3], dir[3], maxDist, const GOTAabb*) → 1 | 0`
    (slab method determinista; dir NO necesita normalización: maxDist
    se mide en unidades del parámetro t del rayo).
- Consulta de estructura: `GOT_NodeCount(t)`, `GOT_LeafCount(t)`,
  `GOT_PointCount(t)`, `GOT_Extents(t, GOTAabb* out)`.
- `GOT_Clear(t)`: borra el árbol (vuelve a Init).

## Estructuras de datos

- Nodos en array con índices (no punteros): `{extents GOTAabb, first
  uint32, count uint32, child[8] int32 (-1 = hoja o sin hijos)}`. Las
  hojas referencian rangos `[first, first+count)` del array de puntos
  ORDENADO por el split (los puntos se reordenan en Build: la copia
  interna queda ordenada por posición en el árbol, NO por id).
- El orden ASC de los RESULTADOS no sale del árbol: la query recoge
  los índices que caen y luego ordena por id con inserción sobre el
  buffer del llamador (los caps de resultados son pequeños; el orden
  ASC es contrato de determinismo).

## Construcción (determinista)

1. extents de la raíz = min/max de todos los puntos (por componente).
2. Split: eje = argmax(extents); punto medio EXACTO `(min+max)/2` por
   componente del eje; hijo = bits (x>medio, y>medio, z>medio) → 0..7.
3. Recursión hasta `GOT_MAX_DEPTH` o hoja con ≤ 2 puntos (los puntos
   EN el plano del medio van al hijo del bit menor: `>` estricto —
   regla cerrada y única).
4. Los extents de cada hijo = extents de los puntos QUE CONTIENE (no
   del octante teórico: árbol apretado, sin nodos vacíos).

## Máquina de la query (determinista)

1. Recursión desde la raíz, hijos SIEMPRE 0→7, poda por extents
   (AABB-vs-AABB cerrado).
2. En hoja: test fino punto-a-punto (esfera² o AABB cerrado).
3. Recogida en el buffer del llamador + inserción por id ASC al vuelo
   (los duplicados de id NO se deduplican: el consumidor manda).
4. Si los resultados no caben en cap → -1 (sin recortar).

## Códigos de error

-1 = t/args NULL, n > GOT_MAX_POINTS en Build, cap insuficiente en
query, extents degenerados del RESULTADO no son error (raíz hoja).
GOT_Clear NULL-safe.

## Límites y presupuesto

- 4096 puntos, 2*4096 nodos, profundidad 8, 8 hijos (compilables -D).
- Presupuesto F0 (GT_Budget, medido, fecha en ESTADO.md): Build de
  4096 puntos ≤ 0.50 ms; 1000 queries de esfera r=0.1 sobre 4096
  puntos ≤ 0.50 ms (el par con gworld es F1). ×4 bajo sanitizers.
- Prohibido `-ffast-math` (IEEE-754 y el replay).

## Compile-out

`-DGOT_DISABLED`: stubs (-1/0/NULL), ghost test.

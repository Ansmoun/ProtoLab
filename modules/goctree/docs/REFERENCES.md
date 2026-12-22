# goctree — REFERENCIAS (puerta 1, catálogo §6.10 F0 #10)

Qué se estudió, qué se adopta, qué se descarta y por qué. Sin transcripción
de código. Fichas del cuartel (`Central-/ordenes/ProtoLab/rescate/fichas/`).

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta goctree |
|---|---|---|
| `idtech/alfa-T3-bsp-pvs.md` | partición espacial precomputada, queries por nodo | SÍ el espíritu: la ESTRUCTURA se construye UNA vez por mundo (Build) y las queries solo LEEN; el rebuild explícito cuando el mundo cambia (el motor de la época no muta el árbol por inserción en caliente). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | SÍ el contrato duro: mismo conjunto de puntos + misma construcción = mismo árbol byte a byte (split determinista por eje mayor del extents, mitad EXACTA, orden estable por id); queries deterministas: resultados en orden de id ASC. Gemelos memcmp + golden del digest. |
| `idtech/alfa-T7-frame-memory.md` | memoria por frame | SÍ la forma: arrays fijos con `-D` (nodos y puntos preasignados en Init), CERO malloc tras Init; la query trabaja sobre un buffer de resultados del consumidor (sin alloc). |
| `defold/bravo-D27-buffer.md` | buffers crudos con tamaño explícito | SÍ: la query devuelve `(ids[], n)` con capacidad del llamador; overflow = -1 contable (sin recortar silencioso). |
| `godot/bravo-G19-variant.md` y `ai/*` (consultados) | AABBs y broadphase | Concepto: el test de intersección AABB-vs-punto/AABB es la primitiva única de todo el módulo, escrita UNA vez y verificada con números exactos. |

## Base vendored

Ninguna. C99 puro: octree estático puntero-compacto (nodos en array con
índices, no punteros sueltos), split por el eje mayor del extents del
nodo, 8 hijos numerados por bits (x,y,z → hijo 0..7). Sin SIMD (fuera
del hardware objetivo Celeron 847).

## Práctica del repo que goctree ya sigue

- Errores como valores: Build rechaza con -1 (sin espacio, mundo
  degenerado de extents nulos); query rechaza con -1 (capacidad menor
  que resultados, c NULL); parámetros NULL = -1.
- Determinismo de la casa: recorrido de hijos SIEMPRE 0→7, resultados
  ASC por id de punto; nada de orden dependiente de punteros.
- Presupuesto medido y publicado (roadmap §6.10: gworld+goctree
  ≤ 0.50 ms con 4096 entidades y 1000 queries/frame — el F0 mide el
  goctree solo con GT_Budget y límite duro; el conjunto con gworld es
  de la unidad de integración F1).
- Compile-out `-DGOT_DISABLED` (stubs, ghost test).

## Qué se descarta y por qué

- **Octree dinámico con inserción/borrado en caliente** (motor moderno):
  la época reconstruye; el update por frame de miles de entidades es
  territorio de gworld (grid plano ya existente) — goctree acelera
  queries de UNDO const.
- **Loose octree / octree con mangling de bounds** (Ulrich 2000): la
  ganancia es para mundos con movimiento por frame; aquí el mundo se
  reconstruye explícito y el split exacto es determinista.
- **BVH (fase F1+ del propio roadmap)**: mejor para triángulos y render
  (gmesh/gbatch); el F0 del cuartel pide octree para culling de
  ENTIDADES puntuales.
- **PVS precomputado** (Quake): requiere BSP de mapa y visibilidad
  offline; territorio de gshadows/gscene más adelante.
- **Hilos / SIMD**: una sola hebra dueña (como todo el motor); sin
  AVX (Intel HD 2000).

## Licencias

Sin código de terceros en el módulo. Las fichas citadas son material de
estudio del cuartel (código en repositorios externos, solo concepto).

# ESTADO — ProtoLab/goctree (catálogo §6.10 F0)

- v0.1.0 (OMEGA, 2026-12-18, unidad U-7): F0 completo — octree estático
  puntero-compacto (puertas 1-7; puerta 8 = auditoría de par PENDIENTE).
  - Puertas 1-2 (commit 8043359, ANTES de código): docs/REFERENCIAS.md
    (fichas D5 spatial queries + T7 frame memory; descarta octree
    dinámico/loose/rebalanceo, kv de ids, memoria dinámica) y
    docs/DISENO.md (API completa, split por eje mayor con punto medio
    EXACTO (min+max)/2, hijo por bits con regla cerrada ≤, extents
    apretados, hoja ≤ GOT_LEAF_MAX 2 o depth 8, queries ASC por id,
    presupuesto, compile-out).
  - `src/goctree.h` + `src/goctree_core.c`: GOTInit/Clear/Build/
    QueryPoint/QueryAabb/RayAabb/NodeCount/LeafCount/PointCount/Extents.
    Árbol de memoria FIJA dentro del handle (GOT_MAX_NODES 2·4096):
    sin malloc en ningún camino. Partición estable con buffer estático
    del módulo (una sola hebra dueña, T7). Ray-AABB slab method sin
    normalizar dir (maxDist en unidades de |dir| tal cual).
  - Oráculo F0 (gtest) 54 checks, 0 fallos: correctitud contra FUERZA
    BRUTA (la casa no confía el árbol para validar el árbol), esfera y
    AABB, radio 0 exacto, bordes cerrados incluidos, ASC por id con
    ids desordenados de entrada, cap insuficiente = -1 SIN recortar,
    radio negativo/t NULL = -1, techo GOT_MAX_POINTS+1 = -1, gemelos
    memcmp de nodes y pts reordenados con 4096 puntos LCG, 50 queries
    muestreadas vs bruta, golden del digest del array de nodos
    (../../test/goctree/golden/got_digest_v1.txt), Clear vuelve a vacío, fuzz 20k
    con modelo espejo por iteración (reconstruir/query esfera/query
    aabb/cap).
  - Ghost test: compile-out -DGOT_DISABLED, 9 checks (stubs = -1, sin
    explosión, extents limpios).
  - Demo headless f0demo: 6/6 fases DEMO_OK (escena 512 puntos, esfera
    == bruta con poda visible, AABB cerrada, rayo 1/0, determinismo ×2
    byte a byte, presupuesto).
  - ASan+UBSan limpio en 3 binarios (f0 + ghost + demo).
  - Presupuesto 2026-12-18 (GT_Budget, gcc -O2): Build 4096 puntos =
    0.41-0.47 ms ≤ 0.50 (2000 muestras); 1000 queries esfera r=0.1
    sobre 4096 pts = 0.28-0.32 ms ≤ 0.50 (roadmap §6.10 F0). Bajo
    sanitizers el límite corre ×4 (0.86 / 1.05 ms medidos,
    instrumentación).
  - BUGS cazados por el propio oráculo antes del commit (puerta 4):
    (1) `construir` NO incrementaba t->nNodes → todos los nodos se
    escribían en el índice 0 y cada nodo era su propio hijo →
    recursión infinita de query (segfault); (2) child[hMay] apuntaba a
    t->nNodes-1 (último nodo creado = descendiente PROFUNDO del
    subárbol >, no su raíz) → queries perdían puntos silenciosamente
    (el fuzz lo cazó 4930/20000); el fix reserva idxMay = t->nNodes
    ENTRE las dos recursiones. (3) La demo comparaba ids de fases
    distintas (nt reutilizado) — bug del test, no del núcleo.
- Pendiente (F1): ray-traverse del árbol (no solo ray-AABB de cajas),
  si el roadmap lo pide; puerta 8 auditoría de par.

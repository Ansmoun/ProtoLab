# goctree — módulo NUEVO (catálogo §6.10 F0): octree estático puntero-compacto

Consultas espaciales sobre hasta GOT_MAX_POINTS 4096 puntos: esfera,
AABB y ray-AABB, en orden ASC por id. Núcleo C99 headless: sin GPU, sin
reloj, sin malloc; árbol de memoria fija dentro del handle. Compile-out
`-DGOT_DISABLED`.

## Uso mínimo

```c
GOTree tr;
GOT_Init(&tr);
GOT_Build(&tr, puntos, n);                    /* copia + particiona */
int32_t ids[64];
int n = GOT_QueryPoint(&tr, x, y, z, radio, ids, 64);  /* esfera, ASC */
int m = GOT_QueryAabb(&tr, &caja, ids, 64);            /* AABB cerrada */
int hit = GOT_RayAabb(&tr, origen, dir, maxDist, &caja); /* slab 1/0 */
```

## Verificación (oráculo F0, `make test`)

- `test_goctree_f0` (gtest): la CORRECTITUD no se confía al árbol —
  cada query se compara contra fuerza bruta (barrido lineal de los
  puntos), radio 0, bordes cerrados, cap insuficiente = -1, radio
  negativo = -1, techo GOT_MAX_POINTS exacto (-1), gemelos memcmp de
  nodos y puntos reordenados, 50 queries muestreadas contra bruta,
  fuzz 20k con modelo espejo por iteración, golden del digest del
  árbol (got_digest_v1.txt). 54 checks, 0 fallos.
- `test_goctree_ghost`: compile-out `-DGOT_DISABLED` (stubs = -1, sin
  explosión). 9 checks.
- Demo headless `make f0demo`: escena de 512 puntos, esfera/AABB vs
  fuerza bruta, rayo, determinismo ×2, presupuesto. 6/6 fases.
- ASan+UBSan limpio (presupuesto ×4 bajo sanitizers: el muro es la
  instrumentación, no el núcleo).

## Presupuesto

Build 4096 puntos ≤ 0.50 ms y 1000 queries de esfera (r=0.1) ≤ 0.50 ms
(roadmap §6.10 F0). Medidos con GT_Budget, gcc -O2; fecha y número
exacto en ESTADO.md y ../../test/goctree/ultima_corrida.log.

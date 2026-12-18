# gdraw — módulo NUEVO (catálogo §6.10 F0 #8): debug draw

Primitivas de depuración (líneas, AABBs, OBBs, esferas wireframe, texto
flotante) expandidas a streams de vértices COMO DATOS, en orden de
inserción estable. Núcleo C99 headless: sin GPU, sin reloj, sin malloc;
la capa raylib (F1) consume los streams. Compile-out `-DGD_DISABLED`.

## Uso mínimo

```c
GDDraw d;
GD_Init(&d);
GD_Begin(&d);
GD_AABB(&d, min, max, 0x00FF00FFu);            /* caja del jugador */
GD_OBB(&d, centro, half, m, 0x00FFFFFFu);      /* hitbox orientada */
GD_Sphere(&d, centro, 2.5f, 0xFFFF0080u);      /* radio de ataque */
GD_Line(&d, a, b, 0xFF0000FFu);                /* raya */
GD_Text(&d, pos, "JUGADOR", 0xFFFFFFFFu);      /* texto flotante */
GD_End(&d);
GDView v;
GD_View(&d, &v);   /* streams de solo lectura para el backend */
```

## Verificación (oráculo F0, `make test`)

- `test_gdraw_f0` (gtest): expansión exacta de primitivas (tabla de
  aristas de la casa, M·v column-major, tabla de círculo bit a bit),
  rechazo SIN efecto parcial, techo MAX_PRIMS/MAX_TEXT exacto,
  gemelos memcmp, fuzz 20k con modelo espejo de presupuesto/capacidad,
  golden del digest del frame. 59 checks, 0 fallos.
- `test_gdraw_ghost`: compile-out `-DGD_DISABLED` (stubs = -1, sin
  explosión).
- Demo headless `make f0demo`: escena de depuración, frame memory,
  determinismo ×2, presupuesto.
- ASan+UBSan limpio (presupuesto ×4 bajo sanitizers: el muro es la
  instrumentación, no el núcleo).

## Presupuesto

Frame completo de 680 prims (500 líneas + 100 AABBs + 50 OBBs + 10
esferas + 20 textos): medido con GT_Budget, límite duro 0.30 ms
(roadmap §6.10 F1). Fecha y número exacto en ESTADO.md y
tests/ultima_corrida.log.

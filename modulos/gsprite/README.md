# gsprite (R1) — sprites 2D en lotes ordenados por estado

Módulo del motor ProtoLab: recibe sprites como **datos** (posición, tamaño,
UV, capa, textura) y emite **lotes** (runs contiguos con la misma textura
dentro de la capa), ordenados por (capa, textura) con orden estable. El
núcleo SOLO DECIDE; los píxeles los sube el consumidor (`gsb_raylib.h`
incluye una capa fina con `DrawTexturePro` por lote).

## API (`src/gsb.h`)

- `GSB_Init(&b)` — prepara el batcher (8192 sprites, 8 capas, 16 texturas).
- `GSB_Begin(&b)` / `GSB_Add(&b, &sprite)` / `GSB_End(&b)` — marco de frame;
  `End` ordena (counting sort O(n) por clave `capa*16+tex`) y arma lotes.
- `GSB_BatchCount(&b)` / `GSB_BatchAt(&b, i)` / `GSB_SpriteAt(&b, i)` —
  acceso de solo lectura al resultado, en orden de dibujo.
- `GSB_Draw(&b, texturas)` — capa raylib: liga la textura del lote y dibuja.

Sin malloc en el camino caliente. Compile-out con `-DGSB_DISABLED` (stubs
vacíos, coste cero). `GSB_BatchAt` (no `GSB_Batch`, que es el tipo).

## Contrato de coste (docs/MOTOR.md)

Begin + Add* + End con 5000 sprites <= **0.1 ms** por frame. Medido:
**0.055 ms** (bench del oráculo, 5000 sprites / 128 lotes).

## Verificación (oráculo)

- `make test` — `tests/test_gsb.c`: **18234/18234** asserts en verde
  (orden estable, lotes = runs contiguos, recortes de capa/tex, vacío,
  llenado, idempotencia de End, ghost, coste 0.055 ms <= 0.1 ms).
- `make ghost` — compila fuera con `-DGSB_DISABLED`.
- `make asan` — ASan+UBSan limpio.
- `make r1` — demo determinista (paso fijo 60 Hz): 5000 sprites con 3
  texturas procedurales; captura ×2 idéntica byte a byte (`cmp`).

## Demo

`./build/demo` — 5000 sprites en movimiento (senos deterministas
cuantizados a rejilla de 8 px), HUD con nº de lotes. Teclas: `+`/`-`
densidad, ESPACIO pausa. `--shot ruta --frames N` para captura
determinista.

## Presupuesto de rendimiento

Begin + Add×5000 + End = **0.055 ms** (bench del oráculo; contrato <= 0.1
ms). Sin malloc en el camino caliente; counting sort O(n). Bajo ASan/UBSan
(-O1 instrumentado) los presupuestos se certifican a -O2 nativo
(precedente gconf/gphys).

## Demo visual (madurez autónoma)

```sh
make glshot   # 120 frames deterministas (paso fijo 60 Hz), deja
              # demo/captura_final.png y pasa tests/pixel_oracle.py
```

Capturas consecutivas idénticas byte a byte (cmp ×2). El oráculo de
píxeles falla si hay pantalla negra o no se ven los 5000 sprites de las
3 texturas procedurales ni el HUD de lotes. Fix de evidencia: la captura
se toma FUERA del bucle (dentro, antes del swap, este raylib devolvía
solo el fondo).

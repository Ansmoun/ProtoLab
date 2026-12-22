# procedural/ — Módulo 9: Generación Procedural y Determinismo

Sin aplicación propia: el día que haga falta generar algo, se activa.
PRNG entero portable, streams independientes, ruido fBm y mazos de Rogue —
misma semilla = mismo mundo EN CUALQUIER MÁQUINA.

## Qué hay

```
procedural/
  Makefile            test | ghost | demo | shot | clean
  src/rlpg.h          API pública (compile-out -DRLPG_DISABLED)
  src/rlpg_core.c     xorshift64* + streams + ruido + mazos (todo entero)
  ../../examples/procedural/demo.c         "el taller de mundos": mazo + terreno con una semilla
  ../../test/procedural/test_core.c   oráculo determinista (29 checks con números)
  ../../test/procedural/ghost.c       compile-out
  docs/MOTOR.md       método de los dos mundos (ANTES de programar)
  docs/API.md         referencia de la API
  docs/ROADMAP.md     qué falta (WFC, biomas, etc.)
  ESTADO.md           unidades cerradas con evidencia
```

## Uso mínimo

```c
RLPG_Rng rng;
RLPG_Stream(&rng, masterSeed, 1);        // stream propio del sistema 1
int v = RLPG_NextRange(&rng, 3, 7);
float n = RLPG_Fbm2(seed, x, y, 4, 0.5f);           // ruido fractal
RLPG_Fbm2Field(seed, 0, 0, 16, 4, 0.5f, campo, 64, 64);  // heightmap listo
RLPG_DungeonCfg cfg = { .gw = 48, .gh = 32, .roomTarget = 12, ... };
int salas = RLPG_DungeonGen(seed, &cfg, &mazo);
bool ok = RLPG_DungeonConnected(&mazo);    // BFS: todo conectado
```

## Verificar

```bash
make test    # 29/29: determinismo memcmp=0, streams independientes,
             #        ruido continuo/acotado, mazo conectado por BFS,
             #        presupuestos, límites
make ghost   # compila fuera con -DRLPG_DISABLED
make demo    # "el taller de mundos" (ESPACIO nueva semilla, R la repite)
```

## Parámetros (nada de todo-o-nada)

- fBm: octavas (1-8) y persistencia; el campo es un heightmap de bytes
  listo para `RLR3_TerrainFromBytes` (Representación 3D (7)).
- Mazo: rejilla, nº de salas deseado, tamaños min/max, intentos.
- Presupuestos medidos: fBm 64×64 4 octavas = 0.03839 ms; mazo 32×32
  12 salas = 0.00604 ms (límite 0.05 cada uno).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scopes `rlpg_dungeon`, `rlpg_fbm`).
- **Representación 3D (7)**: el campo fBm ES un heightmap de bytes —
  composición directa (demostrada en el oráculo).

## Presupuesto de rendimiento (medido, verificado por el oráculo)

fBm 64x64 4 octavas = 0.037 ms (contrato ≤ 0.05), mazo 32x32 12 salas =
0.006 ms (≤ 0.05), warped 64x64 = 0.48 ms (≤ 1.0), biomas 32x32 =
0.0016 ms (≤ 0.05), cero malloc, determinismo bit a bit (warped ==
por-punto). El draw son rects planos: trivial para cualquier GPU,
objetivo interno >=60 fps equivalentes sobrado.

## Madurez autónoma: captura + oráculo de píxeles

El paquete de evidencia del registry se reproduce exacto con:

```bash
make test                   # oráculo headless: 89/89 + puente 23/23
make glshot                 # RAYLIB_HOME=/workspace/raylib-src-6
# (equivalente: LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu \
#  DISPLAY=:99 ./build/demo --shot ../../examples/procedural/captura_final.png --frames 240)
python3 ../../test/procedural/pixel_oracle.py ../../examples/procedural/captura_final.png   # PIXEL_ORACLE_OK
```

La captura commiteada es `../../examples/procedural/captura_final.png` (960x540, 240 frames,
vista torreón): el oráculo (`../../test/procedural/pixel_oracle.py`, solo stdlib) falla
si la imagen es negra, sin contenido, o si no ve el fondo 3D, las celdas
del torreón, el terreno ni el HUD. Corrida completa en
`../../test/procedural/ultima_corrida.log`.

## Par layout/paint

```c
RLPG_Pair p;
RLPG_PairInit(&p, masterSeed);
uint32_t layout = RLPG_LayoutNext(&p); /* colisión determinista */
uint32_t paint = RLPG_PaintNext(&p);   /* decoración libre */
```

Dos streams independientes de una semilla maestra, con el contrato de
`fast-fps`: consumir paint no mueve layout. Verificación en `make test`
y compile-out con `make ghost`.

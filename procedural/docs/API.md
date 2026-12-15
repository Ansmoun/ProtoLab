# API — Generación Procedural (9)

Header: `src/rlpg.h`. Compile-out: `-DRLPG_DISABLED` (stubs vacíos).
Determinismo de contrato: aritmética ENTERA pura — sin `rand()` de
plataforma ni trigonometría en el generador.

## PRNG (xorshift64*)

| Función | Descripción |
|---|---|
| `void RLPG_Seed(RLPG_Rng*, uint64_t seed)` | Estado inicial (seed 0 → constante propia). |
| `uint32_t RLPG_NextU32(RLPG_Rng*)` | 32 bits uniformes. |
| `float RLPG_NextFloat(RLPG_Rng*)` | [0,1) determinista. |
| `int RLPG_NextRange(RLPG_Rng*, int lo, int hi)` | Entero en [lo,hi] (hi≤lo → lo). |

## Streams deterministas

```c
void RLPG_Stream(RLPG_Rng *rng, uint64_t masterSeed, uint32_t id);
```
Deriva (splitmix64) un stream INDEPENDIENTE por `id`: el sistema del
terreno puede usar id 1, el de enemigos id 2 — consumir uno no mueve al
otro. Mismo maestro → mismos streams siempre (mundo reproducible).

## Ruido

| Función | Descripción |
|---|---|
| `float RLPG_Noise2(seed, x, y)` | Value noise entero (hash + smoothstep), [0,1). |
| `float RLPG_Noise3(seed, x, y, z)` | El mismo hash en 3D. |
| `float RLPG_Fbm2(seed, x, y, octaves, pers)` | fBm por octavas (1-8), normalizado [0,1]. |
| `void RLPG_Fbm2Field(seed, ox, oy, scale, octaves, pers, out, w, h)` | Campo w×h — OPTIMIZADO: hashea la rejilla una vez por octava (no por píxel). 64×64 4 octavas = 0.038 ms. |
| `float RLPG_Fbm2Warped(seed, x, y, octaves, pers, warpAmp, warpScale)` | **Flow noise**: fBm con warping de dominio (Iñigo Quilez moderno + truco de época de desplazar la lookup con ruido barato). `warpAmp` 0 = fBm plano exacto. |
| `void RLPG_Fbm2WarpedField(seed, ox, oy, scale, oct, pers, warpAmp, warpScale, out, w, h)` | Campo warped, por-punto (correcto a cualquier frecuencia: el camino rápido de Fbm2Field no resuelve >1 celda/píxel). ~3× fBm: 64×64 4 octavas = 0.52 ms. Bit-igual al por-punto. |

El campo es directamente convertible a heightmap de bytes
(`(uint8_t)(v*255)`) para `RLR3_TerrainFromBytes` (Representación 3D (7)).

## Biomas por capas

Clásico de la época (Minecraft/Noita): bandas de altura + clima, todo
parametrizable en `RLPG_BiomeTable` (`RLPG_BiomeDefault` = valores por
defecto). Sin estado, determinista; `temp`/`humid` NULL = mundo templado
(solo bandas de altura).

| Función | Descripción |
|---|---|
| `RLPG_Biome RLPG_BiomeAt(t, height, temp, humid)` | Clasifica un punto: agua→playa→(desierto/bosque/pradera por clima)→roca→nieve. |
| `void RLPG_BiomeField(t, height, temp, humid, out, w, h)` | Campo completo w×h (uint8). 32×32 = 0.0016 ms. |

## Wave Function Collapse (tiles con aristas)

Modelo de aristas: cada `RLPG_WfcTile` declara el color de sus 4 bordes
(N,E,S,W); dos tiles son vecinos si coinciden en el contacto. Colapso por
mínima entropía (empate → menor índice de celda), propagación con máscaras
de compatibilidad precalculadas, y **8 reintentos deterministas** con
semilla derivada si un intento cae en contradicción (sin retroceso, como
en la época). Sin malloc, ≤ 1024 celdas, ≤ 16 tiles.

| Función | Descripción |
|---|---|
| `int RLPG_WfcRun(tiles, nTiles, w, h, seed, out)` | 0 = colapsado (out = índice de tile por celda), -1 = contradicción tras los 8 intentos. 32×32 con 16 tiles ≈ 4.8 ms. |

## Mazos de Rogue

```c
typedef struct RLPG_Room { int x, y, w, h; } RLPG_Room;
typedef struct RLPG_Dungeon {
    int gw, gh;                  // rejilla efectiva (≤ 64×64)
    uint8_t grid[64*64];         // 0 vacío, 1 sala, 2 pasillo
    int roomCount;
    RLPG_Room rooms[32];
} RLPG_Dungeon;
```

| Función | Descripción |
|---|---|
| `int RLPG_DungeonGen(uint64_t seed, const RLPG_DungeonCfg*, RLPG_Dungeon *out)` | Salas sin solapar (margen 1) + pasillos en L que las conectan por orden. Devuelve salas colocadas (0 = fallo). |
| `bool RLPG_DungeonConnected(const RLPG_Dungeon*)` | BFS: todas las salas alcanzables. |

```c
typedef struct RLPG_DungeonCfg {
    int gw, gh;              // rejilla (≤ 64)
    int roomTarget;          // salas deseadas
    int minW, minH, maxW, maxH;
    int tries;               // intentos de colocación por sala
} RLPG_DungeonCfg;
```

## Contrato

- Misma semilla → misma secuencia/campo/mazo en cualquier máquina (memcmp=0).
- fBm 64×64 4 octavas = 0.03839 ms; mazo 32×32 12 salas = 0.00604 ms
  (límite 0.05 ms cada uno).
- WFC 32×32 con 16 tiles = 4.88 ms (límite 8 ms); cuevas 48×48 5 pasos
  = 0.24 ms (límite 1 ms).
- Sin malloc; buffers estáticos.
- `-DRLPG_DISABLED` compila fuera con stubs vacíos.

## API ampliada (unidades 4–9)

```c
// streams: RLPG_Stream(&rng, masterSeed, id) — consumir uno no mueve otros
// flow noise: RLPG_Fbm2Warped / RLPG_Fbm2WarpedField (warping de dominio,
//   warpAmp 0 = fBm plano; 3 evaluaciones de fBm por punto)
// biomas: RLPG_BiomeTable + RLPG_BiomeDefault/BiomeAt/BiomeField
//   (bandas de altura + clima: agua/arena/pradera/bosque/desierto/roca/nieve)
// poblado: RLPG_Populate(mazo, seed, cofres/sala, enemigos/sala, out, max)
//   — props anclados a salas, un stream por sala
// WFC: RLPG_WfcRun(tiles, nTiles, w, h, seed, out) — modelo de aristas,
//   colapso por mínima entropía, 8 reintentos deterministas; 0 ok / -1 contradicción
// cuevas: RLPG_CavesCfg + RLPG_CavesDefault/CavesGen
typedef struct RLPG_CavesCfg {
    int   w, h;        // rejilla (≤ 64)
    float fill;        // prob. inicial de muro [0,1]
    int   steps;       // pasadas de smoothing CA (0 = solo siembra)
    int   birth;       // vecinos ≥ birth → nace muro (tip. 5)
    int   survive;     // vecinos ≥ survive → sobrevive (tip. 4)
    float fbmBias;     // 0 = siembra uniforme; >0 mezcla umbral fBm
    float fbmScale;    // escala del fBm de siembra
    int   border;      // 1 = borde siempre muro
} RLPG_CavesCfg;
// out: w*h bytes, 1 = muro, 0 = suelo
```


## API ampliada (unidad 10: semillas legibles)

```c
// texto libre -> semilla: entero decimal se usa tal cual; otro texto pasa
//   por FNV-1a 64; NULL/vacío = semilla por defecto (0x9E3779B97F4A7C15)
uint64_t RLPG_SeedFromText(const char *text);   // "TALLER-42" ó "20261215"

// semilla -> código compartible: base32 Crockford (sin I/L/O/U) en grupos
//   5-4-4, 13 chars = 64 bits exactos + guiones; out >= RLPG_SEED_CODE_LEN (16)
void RLPG_SeedEncode(uint64_t seed, char *out);   // "XXXXX-XXXX-XXXX"

// código -> semilla: acepta minúsculas y las confusiones de dictado
//   (O->0, I/L->1, U->V); rechaza longitud/alfabeto/NULL con -1; 0 = ok
int  RLPG_SeedDecode(const char *code, uint64_t *out);
```

- Roundtrip garantizado: Encode(Decode(code)) == code; Decode(Encode(s)) == s
  (verificado con 1000 semillas de 64 bits).
- El código compartido reproduce el MISMO mundo: memcmp de cuevas 48×48
  idéntico desde la semilla o desde el código.

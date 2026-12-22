/* rlpg.h — Generacion Procedural y Determinismo (9): nucleo puro.
 * Headless, determinista (aritmetica entera pura), sin malloc.
 * La capa raylib (rlpg_raylib.h) solo DIBUJA lo que este nucleo genera.
 *
 * Compile-out:  -DRLPG_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/ENGINE.md):
 *   - xorshift64* entero: misma semilla = misma secuencia EN CUALQUIER MAQUINA.
 *   - Streams derivados por sistema: consumir uno no mueve a los demas.
 *   - Value noise entero 2D/3D + fBm por octavas.
 *   - Mazos de Rogue: salas sin solaparse + pasillos en L conectados.
 */
#ifndef RLPG_H
#define RLPG_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLPG_MAX_ROOMS
#define RLPG_MAX_ROOMS 32
#endif
#ifndef RLPG_MAX_GRID
#define RLPG_MAX_GRID 64
#endif

typedef struct RLPG_Rng { uint64_t state; } RLPG_Rng;

/* ---- PRNG (el nucleo de todo) -------------------------------------- */
void     RLPG_Seed(RLPG_Rng *rng, uint64_t seed);
uint32_t RLPG_NextU32(RLPG_Rng *rng);          /* 32 bits uniformes     */
float    RLPG_NextFloat(RLPG_Rng *rng);        /* [0,1) determinista    */
int      RLPG_NextRange(RLPG_Rng *rng, int lo, int hi); /* [lo,hi] entero */

/* ---- streams deterministas ----------------------------------------- */
/* Deriva un stream independiente del maestro: RLPG_Stream(&rng, seed, id).
 * Consumir este stream NO afecta a otro con distinto id. */
void     RLPG_Stream(RLPG_Rng *rng, uint64_t masterSeed, uint32_t id);

/* Par layout/paint: layout determinista para colisión y paint libre para
 * decoración. Consumir uno no mueve al otro. */
typedef struct RLPG_Pair { RLPG_Rng layout, paint; } RLPG_Pair;
void     RLPG_PairInit(RLPG_Pair *p, uint64_t masterSeed);
uint32_t RLPG_LayoutNext(RLPG_Pair *p);
uint32_t RLPG_PaintNext(RLPG_Pair *p);

/* ---- ruido ---------------------------------------------------------- */
/* Value noise entero (hash + smoothstep), 2D y 3D: [0,1). */
float    RLPG_Noise2(uint64_t seed, float x, float y);
float    RLPG_Noise3(uint64_t seed, float x, float y, float z);
/* fBm: octavas oct, persistencia pers (cada octava aporta pers^i). */
float    RLPG_Fbm2(uint64_t seed, float x, float y,
                   int octaves, float pers);
void     RLPG_Fbm2Field(uint64_t seed, float ox, float oy, float scale,
                        int octaves, float pers,
                        float *out, int w, int h);   /* w*h floats fila a fila */

/* flow noise: fBm con warping de dominio (Iñigo Quilez moderno + el truco
 * de la época de desplazar la lookup con otro ruido barato). warpAmp 0 =
 * fBm plano. Tres evaluaciones de fBm por punto (dos de warp a 3 octavas). */
float    RLPG_Fbm2Warped(uint64_t seed, float x, float y,
                         int octaves, float pers,
                         float warpAmp, float warpScale);
void     RLPG_Fbm2WarpedField(uint64_t seed, float ox, float oy, float scale,
                              int octaves, float pers,
                              float warpAmp, float warpScale,
                              float *out, int w, int h);

/* ---- biomas por capas ------------------------------------------------ */
/* Clasico de la época (Minecraft/Noita): bandas de altura + clima.
 * Parametrizable al completo; sin estado, determinista. */
typedef enum {
    RLPG_BIOME_WATER = 0, RLPG_BIOME_SAND, RLPG_BIOME_GRASS,
    RLPG_BIOME_FOREST, RLPG_BIOME_DESERT, RLPG_BIOME_ROCK,
    RLPG_BIOME_SNOW, RLPG_BIOME_MAX
} RLPG_Biome;

typedef struct RLPG_BiomeTable {
    float seaLevel;      /* altura < seaLevel       -> agua            */
    float beach;         /* altura < beach          -> arena (playa)   */
    float rock;          /* altura > rock           -> roca            */
    float snow;          /* altura > snow           -> nieve           */
    float tempHot;       /* temp   > tempHot        -> desierto        */
    float humidWet;      /* humedad > humidWet      -> bosque          */
} RLPG_BiomeTable;

void     RLPG_BiomeDefault(RLPG_BiomeTable *t);
RLPG_Biome RLPG_BiomeAt(const RLPG_BiomeTable *t,
                        float height, float temp, float humid);
void     RLPG_BiomeField(const RLPG_BiomeTable *t,
                         const float *height, const float *temp,
                         const float *humid, uint8_t *out, int w, int h);

/* ---- mazo de Rogue --------------------------------------------------- */
typedef struct RLPG_Room { int x, y, w, h; } RLPG_Room;
typedef struct RLPG_Dungeon {
    int       gw, gh;                     /* rejilla efectiva          */
    uint8_t   grid[RLPG_MAX_GRID * RLPG_MAX_GRID]; /* 0 vacio, 1 sala, 2 pasillo */
    int       roomCount;
    RLPG_Room rooms[RLPG_MAX_ROOMS];
} RLPG_Dungeon;

/* Parametros del mazo. tries = intentos de colocacion por sala. */
typedef struct RLPG_DungeonCfg {
    int gw, gh;          /* rejilla (<= RLPG_MAX_GRID) */
    int roomTarget;      /* salas deseadas             */
    int minW, minH, maxW, maxH;
    int tries;           /* intentos de solape por sala */
} RLPG_DungeonCfg;

/* Genera el mazo. Devuelve el nº de salas colocadas (0 = fallo). */
int      RLPG_DungeonGen(uint64_t seed, const RLPG_DungeonCfg *cfg,
                      RLPG_Dungeon *out);
/* BFS: true si TODAS las salas estan conectadas por grid>0. */
bool     RLPG_DungeonConnected(const RLPG_Dungeon *d);

/* ---- poblado del mazo ------------------------------------------------ */
/* Props anclados a salas: cofres (kind 1) y enemigos (kind 2) en celdas
 * libres de cada sala, cada sala con SU stream (RLPG_Stream(seed, sala)).
 * Determinista; el mazo no se modifica. Devuelve el nº de props. */
#define RLPG_PROP_CHEST  1
#define RLPG_PROP_ENEMY  2
typedef struct RLPG_Prop { int room, x, y; uint8_t kind; } RLPG_Prop;

int      RLPG_Populate(const RLPG_Dungeon *d, uint64_t seed,
                       int chestsPerRoom, int enemiesPerRoom,
                       RLPG_Prop *out, int max);

/* ---- Wave Function Collapse (tiles con aristas) ----------------------- */
/* Modelo simple de aristas: cada tile declara el color de sus 4 bordes
 * (N,E,S,W). Dos tiles son vecinos si coinciden las aristas en contacto.
 * Determinista: colapso por mínima entropía (empate -> menor índice de
 * celda; elección de tile por stream del seed). Sin malloc.
 * out: índice de tile por celda (w*h), 0xFF si contradicción.
 * Devuelve 0 = colapsado, -1 = contradicción. */
#define RLPG_WFC_MAX_TILES 16
typedef struct RLPG_WfcTile { uint8_t n, e, s, w; } RLPG_WfcTile;

int      RLPG_WfcRun(const RLPG_WfcTile *tiles, int nTiles,
                     int w, int h, uint64_t seed, uint8_t *out);

/* ---- cuevas por automatas celulares ---------------------------------- */
/* Epoca (Rogue/Brogue, anni 80): reglas de vida/muerte tipo Juego de la
 * Vida esculpen la roca: un muro nace con `birth` vecinos-muro, sobrevive
 * con `survive`; `steps` pasadas de smoothing. Moderno (Noita/Quilez): el
 * estado INICIAL se siembra con fBm (`fbmBias` mezcla el umbral) para
 * cuevas con estratos y direccion, no sal al azar. Fusion: semilla fBm
 * + smoothing CA, todo parametrizable y determinista.
 * out: w*h bytes, 1 = muro, 0 = suelo. */
#define RLPG_CAVES_MAX 64
typedef struct RLPG_CavesCfg {
    int   w, h;        /* rejilla (<= RLPG_CAVES_MAX)                  */
    float fill;        /* prob. inicial de muro [0,1]                  */
    int   steps;       /* pasadas de smoothing (0 = solo la siembra)   */
    int   birth;       /* vecinos-muro >= birth -> nace muro  (tip. 5) */
    int   survive;     /* vecinos-muro >= survive -> sobrevive (tip. 4)*/
    float fbmBias;     /* 0 = siembra uniforme; >0 mezcla umbral fBm   */
    float fbmScale;    /* escala del fBm de siembra                    */
    int   border;      /* 1 = borde siempre muro (cueva cerrada)       */
} RLPG_CavesCfg;

void RLPG_CavesDefault(RLPG_CavesCfg *c);
void RLPG_CavesGen(uint64_t seed, const RLPG_CavesCfg *cfg, uint8_t *out);

/* ---- semillas legibles ------------------------------------------------ */
/* Epoca: codigos cortos en mayusculas de los shareware/roguelike, que se
 * copiaban a mano y por voz. Moderno: alfabeto Crockford base32 (sin
 * I/L/O/U para no confundir con 1/0 al dictar). Fusion: base32 Crockford
 * en grupos 5-4-4 ("T4XXX-XXXX-XXXX"), 13 chars = 64 bits exactos.
 * RLPG_SeedEncode: escribe el codigo canonico + NUL (out >= 17 bytes).
 * RLPG_SeedDecode: acepta el canonico con guiones opcionales, minusculas
 * y confusiones tipicas (O->0, I/L->1, U->V). 0 ok, -1 invalido.
 * RLPG_SeedFromText: texto libre -> semilla (FNV-1a 64), para usar
 * "TALLER-42" como semilla directamente. */
#define RLPG_SEED_CODE_LEN 16   /* 13 chars + 2 guiones + NUL */
void RLPG_SeedEncode(uint64_t seed, char *out);
int  RLPG_SeedDecode(const char *code, uint64_t *out);
uint64_t RLPG_SeedFromText(const char *text);

#ifdef __cplusplus
}
#endif
#endif /* RLPG_H */

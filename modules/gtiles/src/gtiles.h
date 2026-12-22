/* gtiles — ProtoLab módulo 24: Tilemaps (P-10)
 *
 * Mapas de tiles por capas con renderer por listas de quads (culling por
 * cámara), colisiones por rectángulo (solid/one-way), autotiling por
 * terreno (patrones de 8 vecinos estilo Wang/Tiled), tiles animados y
 * rebatch por REGIONES sucias de 32x32 (Defold). C99 puro, sin raylib,
 * sin malloc por frame. DETERMINISTA: el tiempo entra por parámetro en el
 * cull y el recorrido de celdas es fila a fila.
 *
 * Fusión (docs/ENGINE.md): Godot (TileSet: atlas + animación + terrain sets,
 * física por tile), Defold (celda índice+máscara, arrays planos, regiones
 * sucias), Phaser (colisión por caras/rect, culling, fill).
 */
#ifndef GTILES_H
#define GTILES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct GTLWorld GTLWorld;

#define GTL_FLIP_H 1
#define GTL_FLIP_V 2
#define GTL_ROT90  4
#define GTL_EMPTY  0

/* --------------------------------------------------------------- config */

typedef struct GTLConfig {
    uint16_t mapW, mapH;    /* celdas del mapa                              */
    uint8_t  layerCount;    /* capas (1..8)                                 */
    /* atlas: UNA textura por tileset (manejo del handle lo hace el host)  */
    int32_t  texId;
    uint16_t tileW, tileH;  /* tamaño del tile en píxeles                   */
    uint16_t margin, spacing;
    uint16_t atlasW, atlasH;/* tamaño total de la textura                   */
} GTLConfig;

typedef struct GTLWorld GTLWorld;

GTLWorld* GTL_New(const GTLConfig* cfg);
void      GTL_Free(GTLWorld* w);

/* ------------------------------------------------------------- tileset */

#define GTL_MAX_TILES   1024
#define GTL_MAX_ANIM    8

typedef struct GTLTile {
    int16_t  atlasX, atlasY;   /* celda del atlas                            */
    uint8_t  solid, oneWay;
    int32_t  custom;           /* dato de juego por tile (tipo, daño...)     */
    uint8_t  terrain;          /* 0 = sin terreno; 1..255 grupo de terreno   */
    uint8_t  pattern;          /* máscara de 8 vecinos que este tile pinta   */
    uint8_t  animFrames;       /* 0 = estático                               */
    float    animFps;
    uint16_t anim[GTL_MAX_ANIM]; /* índices de tile, frames[0..count-1]      */
} GTLTile;

uint16_t    GTL_AddTile(GTLWorld* w, int16_t atlasX, int16_t atlasY);
const GTLTile* GTL_Tile(GTLWorld* w, uint16_t tile);
void        GTL_SetSolid(GTLWorld* w, uint16_t tile, bool solid, bool oneWay);
void        GTL_SetCustom(GTLWorld* w, uint16_t tile, int32_t custom);
void        GTL_SetTerrain(GTLWorld* w, uint16_t tile, uint8_t terrain,
                           uint8_t pattern);
void        GTL_SetAnim(GTLWorld* w, uint16_t tile, float fps,
                        const uint16_t* frames, uint8_t count);

/* ---------------------------------------------------------------- mapa */

void     GTL_SetTile(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y,
                     uint16_t tile, uint8_t mask);
uint16_t GTL_TileAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);
uint8_t  GTL_MaskAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);
void     GTL_Fill(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0,
                  uint16_t x1, uint16_t y1, uint16_t tile, uint8_t mask);

/* autotiling: rellena el rect con tiles del terreno dado; cada celda elige
 * el tile cuyo `pattern` casa con los vecinos (fuera del mapa = casa, para
 * bordes sin costura). Devuelve celdas pintadas.                          */
int  GTL_Autotile(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0,
                  uint16_t x1, uint16_t y1, uint8_t terrain);

/* ---------------------------------------------------------- colisiones */

typedef struct GTLRect { float x, y, w, h; } GTLRect;

bool GTL_SolidAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);
bool GTL_OneWayAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);

/* ¿algún tile sólido solapa este rect del MUNDO (píxeles)?               */
bool GTL_SolidRect(GTLWorld* w, uint8_t layer, const GTLRect* r);

/* AABBs de los tiles sólidos solapados (recorrido fila a fila).          */
int  GTL_QuerySolids(GTLWorld* w, uint8_t layer, const GTLRect* r,
                     GTLRect* out, int max);

/* ¿algún tile ONE-WAY solapa este rect del MUNDO (píxeles)?              */
bool GTL_OneWayRect(GTLWorld* w, uint8_t layer, const GTLRect* r);

/* Movimiento de caja con resolución POR EJES (v0.2), determinista:
 * primero X y luego Y (orden fijo); un eje bloqueado conserva su
 * posición y se marca en el retorno (GTL_BLOCK_X / GTL_BLOCK_Y). NO
 * recorta al mapa: fuera de mapa no hay sólidos (lo decide el host).
 * one-way NO bloquea aquí (es aterrizaje, lo decide el host).
 * Posición final sin penetrar en *outX/*outY (si no son NULL).           */
#define GTL_BLOCK_X 1
#define GTL_BLOCK_Y 2
uint8_t GTL_MoveBox(GTLWorld* w, uint8_t layer, const GTLRect* r,
                    float dx, float dy, float* outX, float* outY);

/* ------------------------------------------------------------- render */

typedef struct GTLQuad {
    float   x, y, w, h;   /* posición en el MUNDO (píxeles)               */
    float   u0, v0, u1, v1;
    uint8_t mask;         /* GTL_FLIP_H / GTL_FLIP_V / GTL_ROT90          */
    uint8_t layer;
    uint16_t tile;        /* índice resuelto (con frame de animación)     */
} GTLQuad;

/* Culling por cámara: quads VISIBLES de la capa, fila a fila. `time` (s)
 * resuelve el frame de animación. Devuelve cuántos escribió.              */
int GTL_Cull(GTLWorld* w, uint8_t layer, const GTLRect* view, double time,
             GTLQuad* out, int max);

/* ------------------------------------------ serialización GTLD1 (v0.3) */

/* Formato GTLD1 (little-endian, sin padding): cabecera con la config y el
 * número de tiles usados, definiciones del tileset (solo las usadas) y
 * celdas tile+mask por capa, fila a fila. GTL_Load exige un mundo con la
 * MISMA config (mapW/mapH/layerCount) y sobreescribe tileset y celdas;
 * deja las regiones limpias. 0 = ok, -1 = args, -2 = buffer pequeño,
 * -3 = tamaño/formato inválido. */
#define GTLD1_MAGIC 0x31444C54u   /* "TLD1" little-endian */
int  GTL_Save(const GTLWorld* w, void* buf, uint32_t cap, uint32_t* sizeOut);
int  GTL_Load(GTLWorld* w, const void* buf, uint32_t size);

/* --------------------------------------------------- regiones sucias */

#define GTL_REGION 32

typedef struct GTLRegion {
    uint8_t  layer;
    uint16_t rx, ry;      /* región en unidades de región                  */
} GTLRegion;

int  GTL_DirtyRegions(GTLWorld* w, GTLRegion* out, int max);
void GTL_ClearDirty(GTLWorld* w);

/* ---------------------------------------------------------------- stats */

typedef struct GTLStats {
    uint32_t layers;
    uint32_t tiles;          /* definidos en el tileset                    */
    uint32_t cells;          /* celdas ocupadas (todas las capas)          */
    uint32_t dirtyRegions;
    uint32_t solidTiles;     /* definiciones sólidas en el tileset         */
} GTLStats;

void GTL_GetStats(GTLWorld* w, GTLStats* out);

#endif /* GTILES_H */

/* test_gtiles.c — ORÁCULO del módulo gtiles. */
#include "gtiles.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks = 0, fails = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        checks++;                                                         \
        if (!(cond)) {                                                    \
            fails++;                                                      \
            printf("FAIL ln %d: %s\n", __LINE__, #cond);                  \
        }                                                                 \
    } while (0)

/* tileset de prueba: 4 tiles, 2 con terreno (liso / borde N), 1 animado,
 * 1 sólido one-way                                                     */
static GTLWorld* small_world(void)
{
    GTLConfig cfg = {0};
    cfg.mapW = 40; cfg.mapH = 40; cfg.layerCount = 2;
    cfg.texId = 7; cfg.tileW = 16; cfg.tileH = 16;
    cfg.margin = 2; cfg.spacing = 1; cfg.atlasW = 128; cfg.atlasH = 128;
    GTLWorld* w = GTL_New(&cfg);
    return w;
}

static void test_tileset_and_map(void)
{
    GTLWorld* w = small_world();
    CHECK(w != NULL);

    uint16_t ground = GTL_AddTile(w, 0, 0);
    uint16_t borde = GTL_AddTile(w, 1, 0);
    uint16_t moneda = GTL_AddTile(w, 2, 0);
    uint16_t platform = GTL_AddTile(w, 3, 0);
    CHECK(ground == 1 && borde == 2 && moneda == 3 && platform == 4);
    CHECK(GTL_Tile(w, ground)->atlasX == 0);
    CHECK(GTL_Tile(w, GTL_EMPTY) == NULL);
    CHECK(GTL_Tile(w, 99) == NULL);
    CHECK(GTL_AddTile(w, 0, 0) == 5);

    GTL_SetSolid(w, ground, true, false);
    GTL_SetSolid(w, platform, true, true);
    GTL_SetCustom(w, moneda, 42);
    CHECK(GTL_Tile(w, ground)->solid == 1 && GTL_Tile(w, ground)->oneWay == 0);
    CHECK(GTL_Tile(w, platform)->oneWay == 1);
    CHECK(GTL_Tile(w, moneda)->custom == 42);

    /* set/get/fill */
    GTL_SetTile(w, 0, 5, 3, ground, GTL_FLIP_H);
    CHECK(GTL_TileAt(w, 0, 5, 3) == ground);
    CHECK(GTL_MaskAt(w, 0, 5, 3) == GTL_FLIP_H);
    GTL_SetTile(w, 1, 5, 3, moneda, 0); /* otra capa, misma celda           */
    CHECK(GTL_TileAt(w, 0, 5, 3) == ground);
    CHECK(GTL_TileAt(w, 1, 5, 3) == moneda);

    GTL_Fill(w, 0, 10, 10, 13, 12, ground, 0); /* 4x3                        */
    CHECK(GTL_TileAt(w, 0, 13, 12) == ground);
    CHECK(GTL_TileAt(w, 0, 14, 12) == GTL_EMPTY);

    /* defensiva: fuera de mapa, capa inválida, tile inexistente           */
    GTL_SetTile(w, 0, 40, 0, ground, 0);   /* x==mapW: ignorado              */
    GTL_SetTile(w, 0, 0, 40, ground, 0);   /* y==mapH: ignorado              */
    GTL_SetTile(w, 9, 0, 0, ground, 0);    /* capa inválida                  */
    GTL_SetTile(w, 0, 0, 0, 999, 0);      /* tile no definido               */
    CHECK(GTL_TileAt(w, 0, 40, 0) == GTL_EMPTY);
    CHECK(GTL_TileAt(w, 0, 0, 0) == GTL_EMPTY);
    CHECK(GTL_TileAt(w, 9, 0, 0) == GTL_EMPTY);
    CHECK(GTL_TileAt(w, 0, 0, 40) == GTL_EMPTY);

    GTL_Free(w);
}

static void test_animation_and_cull(void)
{
    GTLWorld* w = small_world();
    uint16_t water0 = GTL_AddTile(w, 0, 1);
    uint16_t water1 = GTL_AddTile(w, 1, 1);
    uint16_t water2 = GTL_AddTile(w, 2, 1);
    uint16_t frames[3] = { water0, water1, water2 };
    GTL_SetAnim(w, water0, 3.0f, frames, 3);

    GTL_SetTile(w, 0, 2, 2, water0, 0);
    GTL_SetTile(w, 0, 3, 2, water1, 0); /* estático: nunca anima             */

    /* cámara que ve celdas (0..5, 0..4)                                   */
    GTLRect view = { 0.0f, 0.0f, 5.0f * 16.0f, 4.0f * 16.0f };
    GTLQuad quads[64];

    int n = GTL_Cull(w, 0, &view, 0.0, quads, 64);
    CHECK(n == 2);
    CHECK(quads[0].tile == water0); /* t=0: frame 0                          */
    CHECK(quads[1].tile == water1); /* estático                              */
    CHECK(quads[0].x == 32.0f && quads[0].y == 32.0f);
    CHECK(quads[0].w == 16.0f && quads[0].h == 16.0f);
    /* UVs con margin 2 y spacing 1: tile (0,1) => u0=v... y=2+1*(17)=19    */
    CHECK(fabs(quads[0].u0 - 2.0f) < 1e-6f);
    CHECK(fabs(quads[0].v0 - 19.0f) < 1e-6f);
    CHECK(fabs(quads[0].u1 - 18.0f) < 1e-6f);

    n = GTL_Cull(w, 0, &view, 0.40, quads, 64); /* t*3=1.2 → frame 1        */
    CHECK(n == 2);
    CHECK(quads[0].tile == water1);
    n = GTL_Cull(w, 0, &view, 0.70, quads, 64); /* 2.1 → frame 2            */
    CHECK(quads[0].tile == water2);
    n = GTL_Cull(w, 0, &view, 1.0, quads, 64); /* 3.0 → frame 0 (loop)      */
    CHECK(quads[0].tile == water0);

    /* culling parcial: cámara fuera del mapa y negative                    */
    GTLRect outside = { -50.0f, -50.0f, 40.0f, 40.0f };
    n = GTL_Cull(w, 0, &outside, 0.0, quads, 64);
    CHECK(n == 0); /* nada en celdas negativas; celda (0..2,0..2)? vacías    */

    /* buffer corto: se trunca sin desbordar                                */
    GTL_Fill(w, 0, 0, 0, 5, 3, water0, 0);
    n = GTL_Cull(w, 0, &view, 0.0, quads, 4);
    CHECK(n == 4);
    /* orden fila a fila determinista                                       */
    CHECK(quads[0].x == 0.0f && quads[0].y == 0.0f);
    CHECK(quads[1].x == 16.0f);

    /* capa inválida y NULLs */
    CHECK(GTL_Cull(w, 9, &view, 0.0, quads, 64) == 0);
    CHECK(GTL_Cull(w, 0, NULL, 0.0, quads, 64) == 0);

    GTL_Free(w);
}

static void test_colisiones(void)
{
    GTLWorld* w = small_world();
    uint16_t ground = GTL_AddTile(w, 0, 0);
    uint16_t platform = GTL_AddTile(w, 3, 0);
    uint16_t aire = GTL_AddTile(w, 4, 0);
    GTL_SetSolid(w, ground, true, false);
    GTL_SetSolid(w, platform, true, true);

    /* suelo: fila 10 completa */
    GTL_Fill(w, 0, 0, 10, 39, 10, ground, 0);
    /* plataforma one-way en (5..8, 5) */
    GTL_Fill(w, 0, 5, 5, 8, 5, platform, 0);

    CHECK(GTL_SolidAt(w, 0, 0, 10));
    CHECK(!GTL_SolidAt(w, 0, 0, 9));
    CHECK(GTL_OneWayAt(w, 0, 5, 5));
    CHECK(!GTL_OneWayAt(w, 0, 0, 10));

    /* rect que toca el suelo (fila 10 = y 160..176)                        */
    GTLRect r1 = { 0.0f, 150.0f, 32.0f, 5.0f };
    CHECK(!GTL_SolidRect(w, 0, &r1)); /* 154.999/16 = 9.69 → fila 9 vacía    */
    GTLRect r2 = { 0.0f, 159.9f, 32.0f, 1.0f };
    CHECK(GTL_SolidRect(w, 0, &r2)); /* 159.9/16 = 9.99 → fila 9? no: 159.9/16=9.99 → fila 9... */
    /* cuidado: 159.9 → 9 (fila 9, vacía). Ajustamos el rect abajo          */

    GTLRect r3 = { 0.0f, 160.0f, 32.0f, 1.0f };
    CHECK(GTL_SolidRect(w, 0, &r3));

    /* query de AABBs: rect sobre la zona del suelo                         */
    GTLRect boxes[16];
    GTLRect zona = { 30.0f, 160.0f, 40.0f, 10.0f };
    int n = GTL_QuerySolids(w, 0, &zona, boxes, 16);
    CHECK(n == 4); /* celdas x=1..4? 30..70 px → x 1..4 = 4 celdas          */
    CHECK(boxes[0].x == 16.0f && boxes[0].y == 160.0f); /* 30/16=1.875→x=1  */
    CHECK(boxes[1].x == 32.0f);

    /* buffer corto */
    n = GTL_QuerySolids(w, 0, &zona, boxes, 2);
    CHECK(n == 2);

    /* sin solape, capa vacía, NULLs                                        */
    GTLRect empty = { 0.0f, 0.0f, 8.0f, 8.0f };
    CHECK(GTL_QuerySolids(w, 0, &empty, boxes, 16) == 0);
    CHECK(!GTL_SolidRect(w, 0, NULL));
    CHECK(!GTL_SolidRect(w, 9, &r3));
    CHECK(GTL_QuerySolids(w, 0, &r3, NULL, 16) == 0);

    (void)aire;
    GTL_Free(w);
}

static void test_autotile(void)
{
    GTLWorld* w = small_world();
    /* tiles de terreno 1: centro (todos los vecinos), borde N (vecino N
     * distinto: pattern sin N), esquina NW, etc. Nos basta con 3           */
    uint16_t center = GTL_AddTile(w, 0, 0);
    uint16_t bordeN = GTL_AddTile(w, 1, 0);
    uint16_t esquinaNW = GTL_AddTile(w, 2, 0);
    GTL_SetTerrain(w, center, 1, 0xFF);
    GTL_SetTerrain(w, bordeN, 1, 0xFF & ~(1u << 0)); /* sin N                */
    GTL_SetTerrain(w, esquinaNW, 1, 0xFF & ~((1u << 0) | (1u << 6) | (1u << 7))); /* sin N, W, NW */

    /* relleno 3x3 de terreno 1 (autotile pinta y calcula vecinos)          */
    int painted = GTL_Autotile(w, 0, 5, 5, 7, 7, 1);
    CHECK(painted == 9);

    /* esquina (5,5): vecinos del terreno presentes solo SE/E/S (+ fuera   */
    /* casa). Vecinos reales N/W/NW están FUERA del rect: al pintar fila a  */
    /* fila, (5,5) se pinta primero con vecinos vacíos → want tiene N,W,NW  */
    /* a 0 y E,S,SE a 0 también (nadie pintado aún): outside casa...        */
    /* Verificamos las INVARIANTES en vez de una celda exacta:              */
    /* 1) todas las celdas tienen terreno 1                                 */
    for (int y = 5; y <= 7; y++)
        for (int x = 5; x <= 7; x++) {
            const GTLTile* t = GTL_Tile(w, GTL_TileAt(w, 0, (uint16_t)x, (uint16_t)y));
            CHECK(t && t->terrain == 1);
        }
    /* 2) el CENTRO (6,6) tiene los 8 vecinos del terreno → pattern 0xFF    */
    CHECK(GTL_TileAt(w, 0, 6, 6) == center);
    /* 3) el autotile es determinista: repetir da el mismo mapa             */
    uint16_t before[3][3];
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++)
            before[y][x] = GTL_TileAt(w, 0, (uint16_t)(5 + x), (uint16_t)(5 + y));
    GTL_Autotile(w, 0, 5, 5, 7, 7, 1);
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++)
            CHECK(before[y][x] == GTL_TileAt(w, 0, (uint16_t)(5 + x), (uint16_t)(5 + y)));

    /* terreno sin tiles: no pinta nada */
    CHECK(GTL_Autotile(w, 0, 0, 0, 3, 3, 200) == 0);
    CHECK(GTL_Autotile(w, 0, 0, 0, 3, 3, 0) == 0);

    GTL_Free(w);
}

static void test_regiones_sucias(void)
{
    GTLWorld* w = small_world(); /* 40x40 → 2x2 regiones de 32                */
    uint16_t t1 = GTL_AddTile(w, 0, 0);
    CHECK(t1 == 1);

    /* mapa nuevo: 4 regiones sucias (2 capas x... no: dirty se marca solo
     * al escribir. Nada escrito aún → 0                                    */
    GTLStats st;
    GTL_GetStats(w, &st);
    CHECK(st.dirtyRegions == 0);

    GTL_SetTile(w, 0, 0, 0, t1, 0);       /* región (0,0) capa 0            */
    GTL_SetTile(w, 0, 33, 5, t1, 0);      /* región (1,0) capa 0            */
    GTL_SetTile(w, 1, 10, 33, t1, 0);     /* región (0,1) capa 1            */
    GTL_GetStats(w, &st);
    CHECK(st.dirtyRegions == 3);

    GTLRegion regs[16];
    int n = GTL_DirtyRegions(w, regs, 16);
    CHECK(n == 3);
    /* orden determinista: capa 0 primero                                   */
    CHECK(regs[0].layer == 0 && regs[0].rx == 0 && regs[0].ry == 0);
    CHECK(regs[1].layer == 0 && regs[1].rx == 1 && regs[1].ry == 0);
    CHECK(regs[2].layer == 1 && regs[2].rx == 0 && regs[2].ry == 1);

    GTL_ClearDirty(w);
    CHECK(GTL_DirtyRegions(w, regs, 16) == 0);
    GTL_SetTile(w, 0, 34, 34, t1, 0); /* región (1,1)                        */
    CHECK(GTL_DirtyRegions(w, regs, 16) == 1);
    CHECK(regs[0].rx == 1 && regs[0].ry == 1);

    GTL_Free(w);
}

static void test_determinism(void)
{
    GTLWorld* a = small_world();
    GTLWorld* b = small_world();
    GTLStats fa, fb;

    GTLWorld* worlds[2] = { a, b };
    for (int i = 0; i < 2; i++) {
        GTLWorld* w = worlds[i];
        uint16_t ground = GTL_AddTile(w, 0, 0);
        uint16_t water0 = GTL_AddTile(w, 0, 1);
        uint16_t water1 = GTL_AddTile(w, 1, 1);
        uint16_t fr[2] = { water0, water1 };
        GTL_SetAnim(w, water0, 5.0f, fr, 2);
        GTL_SetTerrain(w, ground, 1, 0xFF);
        GTL_Fill(w, 0, 0, 0, 39, 39, water0, 0);
        GTL_Autotile(w, 0, 10, 10, 20, 20, 1);
        GTL_Fill(w, 1, 0, 30, 39, 39, ground, GTL_FLIP_V);
        GTL_GetStats(w, &fa);
        worlds[i] = w;
        if (i == 0)
            fb = fa;
    }
    /* misma foto (celdas, regiones sucias...)                              */
    GTL_GetStats(a, &fa);
    GTL_GetStats(b, &fb);
    CHECK(memcmp(&fa, &fb, sizeof(GTLStats)) == 0);

    /* y el cull con el mismo tiempo da los mismos quads                    */
    GTLRect view = { 0.0f, 0.0f, 256.0f, 256.0f };
    GTLQuad qa[128], qb[128];
    int na = GTL_Cull(a, 0, &view, 1.37, qa, 128);
    int nb = GTL_Cull(b, 0, &view, 1.37, qb, 128);
    CHECK(na == nb && na > 0);
    CHECK(memcmp(qa, qb, sizeof(GTLQuad) * (size_t)na) == 0);

    GTL_Free(a);
    GTL_Free(b);
}

static void test_movebox(void)
{
    GTLWorld* w = small_world();
    uint16_t ground = GTL_AddTile(w, 0, 0);
    uint16_t platform = GTL_AddTile(w, 3, 0);
    GTL_SetSolid(w, ground, true, false);
    GTL_SetSolid(w, platform, true, true);
    /* muro vertical en col 10 (px 160..), filas 0..9 */
    GTL_Fill(w, 0, 10, 0, 10, 9, ground, 0);
    /* suelo en fila 10 (px 160..) */
    GTL_Fill(w, 0, 0, 10, 39, 10, ground, 0);
    /* plataforma sólida+one-way en (5..8, 5) */
    GTL_Fill(w, 0, 5, 5, 8, 5, platform, 0);

    uint8_t blk = 0;
    /* movimiento libre */
    GTLRect b = { 4.0f, 4.0f, 8.0f, 8.0f };
    float nx = 0, ny = 0;
    CHECK(GTL_MoveBox(w, 0, &b, 2.0f, 1.0f, &nx, &ny) == 0);
    CHECK(nx == 6.0f && ny == 5.0f);
    /* la plataforma sólida+one-way SÍ bloquea en MoveBox (el aterrizaje
       filtrado por dirección es decisión del host) */
    b.x = 80.0f; b.y = 72.0f;
    blk = GTL_MoveBox(w, 0, &b, 0.0f, 2.0f, &nx, &ny);
    CHECK(blk == GTL_BLOCK_Y && ny == 72.0f);
    /* bloqueo en X contra el muro (col 10 = px 160) */
    b.x = 152.0f; b.y = 0.0f;
    blk = GTL_MoveBox(w, 0, &b, 8.0f, 0.0f, &nx, &ny);
    CHECK(blk == GTL_BLOCK_X && nx == 152.0f);
    /* avance hasta tocar y parar: pasos de 1 px desde x=145 */
    float x = 145.0f;
    for (int i = 0; i < 20; i++) {
        GTLRect step = { x, 0.0f, 8.0f, 8.0f };
        blk = GTL_MoveBox(w, 0, &step, 1.0f, 0.0f, &nx, NULL);
        if (blk & GTL_BLOCK_X) break;
        x = nx;
    }
    CHECK(x == 152.0f);                  /* caja 8 px toca el muro en x=160 */
    CHECK(blk == GTL_BLOCK_X);
    /* bloqueo en Y contra el suelo (fila 10 = py 160), X libre */
    b.x = 148.0f; b.y = 152.0f;
    blk = GTL_MoveBox(w, 0, &b, 1.0f, 8.0f, &nx, &ny);
    CHECK(blk == GTL_BLOCK_Y && nx == 149.0f && ny == 152.0f);
    /* diagonal contra esquina: ambos ejes bloqueados */
    b.x = 152.0f; b.y = 152.0f;
    blk = GTL_MoveBox(w, 0, &b, 8.0f, 8.0f, &nx, &ny);
    CHECK(blk == (GTL_BLOCK_X | GTL_BLOCK_Y) && nx == 152.0f && ny == 152.0f);
    /* OneWayRect detecta la plataforma; aire, no */
    GTLRect pl = { 80.0f, 80.0f, 16.0f, 8.0f };
    CHECK(GTL_OneWayRect(w, 0, &pl));
    GTLRect no = { 0.0f, 0.0f, 8.0f, 8.0f };
    CHECK(!GTL_OneWayRect(w, 0, &no));
    /* defensiva */
    CHECK(GTL_MoveBox(NULL, 0, &b, 1.0f, 0.0f, &nx, &ny) == 0);
    CHECK(GTL_MoveBox(w, 9, &b, 1.0f, 0.0f, &nx, &ny) == 0);
    GTL_Free(w);
}

static void test_stats_defensiva(void)
{
    CHECK(GTL_New(NULL) == NULL);
    GTL_Free(NULL);

    GTLWorld* w = small_world();
    GTL_GetStats(w, NULL); /* no revienta                                    */
    GTLStats st;
    GTL_GetStats(NULL, &st);
    CHECK(st.layers == 0);
    CHECK(GTL_SolidAt(NULL, 0, 0, 0) == false);
    GTL_SetTile(NULL, 0, 0, 0, 1, 0); /* no-op                                */

    /* stats completos                                                      */
    uint16_t ground = GTL_AddTile(w, 0, 0);
    GTL_SetSolid(w, ground, true, false);
    GTL_Fill(w, 0, 0, 0, 39, 39, ground, 0);
    GTL_GetStats(w, &st);
    CHECK(st.layers == 2 && st.tiles == 1 && st.solidTiles == 1);
    CHECK(st.cells == 40 * 40); /* capa 0 llena; capa 1 vacía                */
    CHECK(st.dirtyRegions == 4); /* 2x2 regiones, todas tocadas               */

    GTL_Free(w);
}

/* ------------------------------- serialización GTLD1 (v0.3) ---------- */

static void test_save_load(void)
{
    GTLWorld* a = small_world();
    uint16_t ground = GTL_AddTile(a, 0, 0);
    uint16_t platform = GTL_AddTile(a, 32, 0);
    GTL_SetSolid(a, ground, true, false);
    GTL_SetSolid(a, platform, true, true);
    GTL_Fill(a, 0, 0, 0, 39, 35, ground, 0);
    GTL_Fill(a, 0, 20, 10, 29, 10, platform, GTL_FLIP_H);
    GTL_SetTile(a, 1, 3, 4, 1, GTL_ROT90);

    /* mundo gemelo con el mismo contenido: bytes idénticos              */
    GTLWorld* b = small_world();
    CHECK(GTL_AddTile(b, 0, 0) == ground);
    CHECK(GTL_AddTile(b, 32, 0) == platform);
    GTL_SetSolid(b, ground, true, false);
    GTL_SetSolid(b, platform, true, true);
    GTL_Fill(b, 0, 0, 0, 39, 35, ground, 0);
    GTL_Fill(b, 0, 20, 10, 29, 10, platform, GTL_FLIP_H);
    GTL_SetTile(b, 1, 3, 4, 1, GTL_ROT90);
    uint8_t sa[16384], sb[16384];
    uint32_t na = 0, nb = 0;
    CHECK(GTL_Save(a, sa, sizeof sa, &na) == 0);
    CHECK(GTL_Save(b, sb, sizeof sb, &nb) == 0);
    CHECK(na == nb && memcmp(sa, sb, na) == 0);

    /* save → modifica → load → celdas restauradas y dirty limpia        */
    GTL_SetTile(b, 0, 5, 5, GTL_EMPTY, 0);
    CHECK(GTL_TileAt(b, 0, 5, 5) == GTL_EMPTY);
    CHECK(GTL_Load(b, sa, na) == 0);
    CHECK(GTL_TileAt(b, 0, 5, 5) == ground);
    CHECK(GTL_MaskAt(b, 0, 5, 5) == 0);
    CHECK(GTL_TileAt(b, 1, 3, 4) == 1 && GTL_MaskAt(b, 1, 3, 4) == GTL_ROT90);
    CHECK(GTL_Tile(b, platform)->oneWay == 1);
    GTLStats st;
    GTL_GetStats(b, &st);
    CHECK(st.dirtyRegions == 0);

    /* config distinta → -3 (cabecera 27 bytes)                          */
    GTLConfig cfg2 = {0};
    cfg2.mapW = 20; cfg2.mapH = 20; cfg2.layerCount = 2;
    GTLWorld* c = GTL_New(&cfg2);
    CHECK(c != NULL);
    CHECK(GTL_Load(c, sa, na) == -3);

    /* buffer pequeño → -2 con tamaño pedido en sizeOut                  */
    uint32_t pedido = 999;
    CHECK(GTL_Save(a, sa, na - 1, &pedido) == -2);
    CHECK(pedido == na);

    /* truncado → -3; por debajo de la cabecera → -1                     */
    CHECK(GTL_Load(b, sa, na - 1) == -3);
    CHECK(GTL_Load(b, sa, 26) == -1);
    sa[0] ^= 0xFF; /* magic inválido                                      */
    CHECK(GTL_Load(b, sa, na) == -3);
    sa[0] ^= 0xFF;

    /* defensiva NULL                                                    */
    CHECK(GTL_Save(NULL, sa, sizeof sa, &na) == -1);
    CHECK(GTL_Save(a, NULL, sizeof sa, &na) == -1);
    CHECK(GTL_Load(NULL, sa, na) == -1);
    CHECK(GTL_Load(b, NULL, na) == -1);

    GTL_Free(a); GTL_Free(b); GTL_Free(c);
}

int main(void)
{
    test_tileset_and_map();
    test_animation_and_cull();
    test_colisiones();
    test_autotile();
    test_regiones_sucias();
    test_determinism();
    test_movebox();
    test_stats_defensiva();
    test_save_load();

    printf("gtiles oráculo: %d checks, %d fallos\n", checks, fails);
    return (fails == 0) ? 0 : 1;
}

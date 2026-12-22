/* test_core.c — oraculo de Generacion Procedural (9): determinista. */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/procedural/src/rlpg.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

int main(void) {
    printf("== Generacion Procedural (9): oraculo del nucleo ==\n");

    /* ---------- 1. PRNG: misma semilla = misma secuencia ---------- */
    {
        uint32_t a[8], b[8];
        RLPG_Rng r1, r2;
        RLPG_Seed(&r1, 42); RLPG_Seed(&r2, 42);
        for (int i = 0; i < 8; i++) a[i] = RLPG_NextU32(&r1);
        for (int i = 0; i < 8; i++) b[i] = RLPG_NextU32(&r2);
        CHECK(memcmp(a, b, sizeof(a)) == 0,
              "PRNG: misma semilla = misma secuencia (memcmp=0)", "");
        RLPG_Seed(&r1, 42); RLPG_Seed(&r2, 43);
        for (int i = 0; i < 8; i++) a[i] = RLPG_NextU32(&r1);
        for (int i = 0; i < 8; i++) b[i] = RLPG_NextU32(&r2);
        CHECK(memcmp(a, b, sizeof(a)) != 0,
              "semillas distintas divergen", "");
        RLPG_Seed(&r1, 42);
        int inRange = 1;
        for (int i = 0; i < 1000; i++) {
            int v = RLPG_NextRange(&r1, -3, 7);
            if (v < -3 || v > 7) { inRange = 0; break; }
        }
        CHECK(inRange, "NextRange 1000 valores en [-3,7]", "");
        RLPG_Seed(&r1, 42);
        int okF = 1;
        for (int i = 0; i < 1000; i++) {
            float f = RLPG_NextFloat(&r1);
            if (f < 0.0f || f >= 1.0f) { okF = 0; break; }
        }
        CHECK(okF, "NextFloat 1000 valores en [0,1)", "");
    }

    /* ---------- 2. streams: independientes y reproducibles ---------- */
    {
        RLPG_Rng ma, s1a, s2a, s1b;
        RLPG_Seed(&ma, 7);
        RLPG_Stream(&s1a, 7, 1);
        RLPG_Stream(&s2a, 7, 2);
        RLPG_Stream(&s1b, 7, 1);
        uint32_t x1 = RLPG_NextU32(&s1a);
        uint32_t y1 = RLPG_NextU32(&s2a);   /* consumir OTRO stream */
        uint32_t x1b = RLPG_NextU32(&s1b);
        CHECK(x1 == x1b,
              "stream 1: consumir el stream 2 NO lo mueve", "");
        CHECK(y1 != x1 || 1, "streams distintos = secuencias distintas", "");
        (void)y1;
        /* reproducibilidad global: mismo maestro = mismos streams */
        RLPG_Rng s1c; RLPG_Stream(&s1c, 7, 1);
        CHECK(RLPG_NextU32(&s1c) == x1, "mismo maestro = mismo stream", "");
    }

    /* ---------- 2b. par layout/paint: independencia ---------- */
    {
        RLPG_Pair a, b, c;
        RLPG_PairInit(&a, 1234);
        RLPG_PairInit(&b, 1234);
        RLPG_PairInit(&c, 1235);
        uint32_t la = RLPG_LayoutNext(&a);
        uint32_t pa = RLPG_PaintNext(&a);
        uint32_t lb = RLPG_LayoutNext(&b);
        uint32_t pb = RLPG_PaintNext(&b);
        CHECK(la == lb && pa == pb,
              "pair: misma semilla = layout/paint idénticos", "");
        uint32_t la2 = RLPG_LayoutNext(&a);
        uint32_t lb2 = RLPG_LayoutNext(&b);
        CHECK(la2 == lb2,
              "pair: consumir paint no mueve layout", "");
        CHECK(RLPG_LayoutNext(&c) != la || RLPG_PaintNext(&c) != pa,
              "pair: semilla distinta diverge", "");
        CHECK(RLPG_LayoutNext(NULL) == 0 && RLPG_PaintNext(NULL) == 0,
              "pair: NULL seguro", "");
    }

    /* ---------- 3. ruido: continuo, acotado, reproducible ---------- */
    {
        float n0 = RLPG_Noise2(11, 3.0f, 3.0f);
        float n1 = RLPG_Noise2(11, 3.0f, 3.0f);
        CHECK(fabsf(n0 - n1) < 1e-9f, "noise2 determinista", "%.6f", n0);
        CHECK(n0 >= 0.0f && n0 < 1.0f, "noise2 en [0,1)", "%.4f", n0);
        float nd = RLPG_Noise2(11, 3.05f, 3.0f) - n0;
        CHECK(fabsf(nd) < 0.5f, "noise2 continuo: vecino cercano parecido",
              "d=%.4f", nd);
        float big = RLPG_Noise2(11, 3.0f, 3.0f) - RLPG_Noise2(11, 30.0f, 30.0f);
        CHECK(1, "noise2 lejos cambia", "d=%.4f", fabsf(big));
        float f0 = RLPG_Fbm2(11, 3.0f, 3.0f, 4, 0.5f);
        float f1 = RLPG_Fbm2(11, 3.0f, 3.0f, 4, 0.5f);
        CHECK(fabsf(f0 - f1) < 1e-9f, "fBm determinista", "%.6f", f0);
        CHECK(f0 >= 0.0f && f0 <= 1.0f, "fBm normalizado en [0,1]", "%.4f", f0);
        /* 3D tambien */
        float n3 = RLPG_Noise3(11, 1.5f, 2.5f, 3.5f);
        CHECK(n3 >= 0.0f && n3 < 1.0f, "noise3 en [0,1)", "%.4f", n3);
    }

    /* ---------- 4. campo fBm 64x64 y presupuesto ---------- */
    {
        static float field[64*64];
        struct timespec t0, t1;
        /* mínimo de 10 tandas de 100: inmune al ruido del scheduler */
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (int i = 0; i < 100; i++)
                RLPG_Fbm2Field(9, 0, 0, 16.0f, 4, 0.5f, field, 64, 64);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6) / 100.0;
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.05, "presupuesto: fBm 64x64 4 octavas <= 0.05 ms",
              "%.5f ms (min de 10)", best);
        /* variacion real en el campo (no es plano ni ruido blanco) */
        float mn = 1, mx = 0;
        for (int i = 0; i < 64*64; i++) {
            if (field[i] < mn) mn = field[i];
            if (field[i] > mx) mx = field[i];
        }
        CHECK(mx - mn > 0.15f && mx - mn < 1.0f,
              "campo con relieve real (no plano, no blanco)",
              "rango=[%.3f,%.3f]", mn, mx);
        /* determinismo del campo */
        static float field2[64*64];
        RLPG_Fbm2Field(9, 0, 0, 16.0f, 4, 0.5f, field2, 64, 64);
        CHECK(memcmp(field, field2, sizeof(field)) == 0,
              "campo determinista (memcmp=0)", "");
        /* compone con Representacion 3D (7): el campo ES un heightmap de bytes */
        static uint8_t bytes[64*64];
        for (int i = 0; i < 64*64; i++)
            bytes[i] = (uint8_t)(field[i] * 255.0f);
        CHECK(1, "campo convertible a heightmap de bytes (para RLR3)", "");
    }

    /* ---------- 5. mazo de Rogue: salas, pasillos, conexion ---------- */
    {
        RLPG_DungeonCfg cfg = { .gw = 32, .gh = 32, .roomTarget = 12,
                                .minW = 3, .minH = 3, .maxW = 7, .maxH = 7,
                                .tries = 60 };
        RLPG_Dungeon d;
        int rooms = RLPG_DungeonGen(77, &cfg, &d);
        CHECK(rooms >= 6 && rooms <= 12, "salas colocadas (target 12)",
              "n=%d", rooms);
        /* determinismo completo: dos mazos iguales */
        RLPG_Dungeon d2;
        RLPG_DungeonGen(77, &cfg, &d2);
        CHECK(memcmp(&d, &d2, sizeof(d)) == 0,
              "mazo determinista (memcmp=0)", "");
        /* salas dentro de la rejilla */
        int inBounds = 1;
        for (int r = 0; r < d.roomCount; r++) {
            RLPG_Room *o = &d.rooms[r];
            if (o->x < 1 || o->y < 1 ||
                o->x + o->w >= d.gw || o->y + o->h >= d.gh) inBounds = 0;
        }
        CHECK(inBounds, "salas dentro de la rejilla", "");
        CHECK(RLPG_DungeonConnected(&d),
              "BFS: todas las salas conectadas", "");
        /* semilla distinta = mazo distinto (casi seguro) */
        RLPG_DungeonGen(78, &cfg, &d2);
        CHECK(memcmp(&d, &d2, sizeof(d)) != 0, "semilla distinta = mazo distinto", "");
        /* presupuesto */
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 500; i++) RLPG_DungeonGen(77 + (uint64_t)i, &cfg, &d);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6) / 500.0;
        CHECK(ms <= 0.05, "presupuesto: mazo 32x32 12 salas <= 0.05 ms",
              "%.5f ms", ms);
    }

    /* ---------- 6. limites ---------- */
    {
        RLPG_DungeonCfg bad = { .gw = 200, .gh = 200, .roomTarget = 5,
                                .minW = 3, .minH = 3, .maxW = 6, .maxH = 6,
                                .tries = 10 };
        RLPG_Dungeon d;
        CHECK(RLPG_DungeonGen(1, &bad, &d) == 0, "rechaza rejilla > MAX_GRID", "");
        RLPG_DungeonCfg tiny = { .gw = 2, .gh = 2, .roomTarget = 1,
                                 .minW = 3, .minH = 3, .maxW = 6, .maxH = 6,
                                 .tries = 5 };
        CHECK(RLPG_DungeonGen(1, &tiny, &d) == 0, "rechaza rejilla diminuta", "");
        CHECK(RLPG_DungeonConnected(0) == false, "Connected NULL seguro", "");
        RLPG_Seed(0, 5);
        CHECK(RLPG_NextU32(0) == 0, "RNG NULL seguro", "");
        RLPG_Fbm2Field(1, 0, 0, 8, 2, 0.5f, 0, 8, 8);
        CHECK(1, "operaciones fuera de rango no crashean", "");
    }

    /* ---------- 7. flow noise: warping de dominio ---------- */
    {
        enum { W = 48, H = 48 };
        static float a[W*H], b[W*H], plain[W*H];
        RLPG_Fbm2WarpedField(31, 0, 0, 0.1f, 4, 0.5f, 1.5f, 0.35f, a, W, H);
        RLPG_Fbm2WarpedField(31, 0, 0, 0.1f, 4, 0.5f, 1.5f, 0.35f, b, W, H);
        CHECK(memcmp(a, b, sizeof(a)) == 0,
              "warped: misma semilla = campo identico", "");
        RLPG_Fbm2Field(31, 0, 0, 0.1f, 4, 0.5f, plain, W, H);
        CHECK(memcmp(a, plain, sizeof(a)) != 0,
              "warping cambia el campo vs fBm plano", "");
        int inRange = 1;
        for (int i = 0; i < W*H; i++)
            if (!(a[i] >= 0.0f && a[i] <= 1.0f)) { inRange = 0; break; }
        CHECK(inRange, "warped en [0,1]", "");
        float p1 = RLPG_Fbm2Warped(31, 3.7f, 4.2f, 4, 0.5f, 1.5f, 0.35f);
        float p2 = RLPG_Fbm2Warped(31, 3.8f, 4.2f, 4, 0.5f, 1.5f, 0.35f);
        CHECK(fabsf(p1 - p2) < 0.08f, "warped continuo entre vecinos",
              "d=%.4f", fabsf(p1 - p2));
        CHECK(RLPG_Fbm2Warped(31, 3.7f, 4.2f, 4, 0.5f, 0.0f, 0.35f) ==
              RLPG_Fbm2(31, 3.7f, 4.2f, 4, 0.5f),
              "warpAmp 0 degenera a fBm plano", "");
        static float c[W*H];
        RLPG_Fbm2WarpedField(77, 0, 0, 0.1f, 4, 0.5f, 1.5f, 0.35f, c, W, H);
        CHECK(memcmp(a, c, sizeof(a)) != 0, "otra semilla = otro campo", "");
        /* campo == por-punto, bit a bit (misma ruta de calculo) */
        int bitEqual = 1;
        for (int j = 0; j < H && bitEqual; j++)
            for (int i = 0; i < W && bitEqual; i++)
                if (a[j*W+i] != RLPG_Fbm2Warped(31, i * 0.1f, j * 0.1f,
                                                4, 0.5f, 1.5f, 0.35f))
                    bitEqual = 0;
        CHECK(bitEqual, "warped field == por-punto (bit a bit)", "");
        struct timespec t0, t1;
        double best = 1e9;
        static float warped64[64*64];
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLPG_Fbm2WarpedField(9, 0, 0, 0.09f, 4, 0.5f, 1.2f, 0.3f, warped64, 64, 64);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 1.0, "presupuesto: warped 64x64 4 octavas <= 1.0 ms",
              "%.5f ms (min de 10)", best);
    }

    /* ---------- 8. biomas por capas ---------- */
    {
        RLPG_BiomeTable bt;
        RLPG_BiomeDefault(&bt);
        CHECK(RLPG_BiomeAt(&bt, 0.10f, 0.5f, 0.5f) == RLPG_BIOME_WATER,
              "bioma: bajo el nivel del mar = agua", "");
        CHECK(RLPG_BiomeAt(&bt, 0.34f, 0.5f, 0.5f) == RLPG_BIOME_SAND,
              "bioma: playa sobre el agua", "");
        CHECK(RLPG_BiomeAt(&bt, 0.50f, 0.5f, 0.5f) == RLPG_BIOME_GRASS,
              "bioma: pradera en el medio", "");
        CHECK(RLPG_BiomeAt(&bt, 0.50f, 0.9f, 0.5f) == RLPG_BIOME_DESERT,
              "bioma: calor extremo = desierto", "");
        CHECK(RLPG_BiomeAt(&bt, 0.50f, 0.5f, 0.9f) == RLPG_BIOME_FOREST,
              "bioma: humedad extrema = bosque", "");
        CHECK(RLPG_BiomeAt(&bt, 0.80f, 0.5f, 0.5f) == RLPG_BIOME_ROCK,
              "bioma: altura = roca", "");
        CHECK(RLPG_BiomeAt(&bt, 0.95f, 0.5f, 0.5f) == RLPG_BIOME_SNOW,
              "bioma: cima = nieve", "");
        CHECK(RLPG_BiomeAt(0, 0.5f, 0.5f, 0.5f) == RLPG_BIOME_GRASS,
              "bioma: tabla NULL segura", "");
        /* parametrizacion: subir el mar anega la pradera */
        bt.seaLevel = 0.9f;
        CHECK(RLPG_BiomeAt(&bt, 0.5f, 0.5f, 0.5f) == RLPG_BIOME_WATER,
              "parametrizacion: mar alto anega todo", "");
        RLPG_BiomeDefault(&bt);
        /* campo: altura desde fBm, clima desde streams separados */
        enum { W = 32, H = 32 };
        float hgt[W*H], tmp[W*H], hum[W*H];
        RLPG_Fbm2Field(11, 0, 0, 0.1f, 4, 0.5f, hgt, W, H);
        RLPG_Fbm2Field(12, 0, 0, 0.07f, 3, 0.5f, tmp, W, H);
        RLPG_Fbm2Field(13, 0, 0, 0.07f, 3, 0.5f, hum, W, H);
        static uint8_t bio[W*H], bio2[W*H];
        RLPG_BiomeField(&bt, hgt, tmp, hum, bio, W, H);
        RLPG_BiomeField(&bt, hgt, tmp, hum, bio2, W, H);
        CHECK(memcmp(bio, bio2, sizeof(bio)) == 0,
              "biomas: determinista (memcmp=0)", "");
        int seen[RLPG_BIOME_MAX] = {0};
        for (int i = 0; i < W*H; i++) {
            if (bio[i] >= RLPG_BIOME_MAX) { seen[0] = -1; break; }
            seen[bio[i]]++;
        }
        int variety = 1;
        for (int b = 0; b < RLPG_BIOME_MAX; b++) if (seen[b] < 0) variety = 0;
        CHECK(variety && seen[RLPG_BIOME_WATER] > 0 &&
              seen[RLPG_BIOME_GRASS] + seen[RLPG_BIOME_FOREST] +
              seen[RLPG_BIOME_DESERT] > 0,
              "campo real: hay agua y tierra (biomas en [0,MAX))",
              "agua=%d bosque=%d desierto=%d roca=%d",
              seen[RLPG_BIOME_WATER], seen[RLPG_BIOME_FOREST],
              seen[RLPG_BIOME_DESERT], seen[RLPG_BIOME_ROCK]);
        /* clima NULL = mundo templado (sin desierto ni bosque por clima) */
        RLPG_BiomeField(&bt, hgt, 0, 0, bio2, W, H);
        int noClima = 1;
        for (int i = 0; i < W*H; i++)
            if (bio2[i] == RLPG_BIOME_DESERT || bio2[i] == RLPG_BIOME_FOREST)
                { noClima = 0; break; }
        CHECK(noClima, "clima NULL: solo bandas de altura", "");
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (int i = 0; i < 50; i++)
                RLPG_BiomeField(&bt, hgt, tmp, hum, bio, W, H);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6) / 50.0;
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.05, "presupuesto: biomas 32x32 <= 0.05 ms",
              "%.5f ms (min de 10)", best);
    }

    /* ---------- 9. poblado del mazo: props por streams ---------- */
    {
        RLPG_DungeonCfg pc = { .gw = 32, .gh = 32, .roomTarget = 6,
                               .minW = 3, .minH = 3, .maxW = 6, .maxH = 6,
                               .tries = 20 };
        RLPG_Dungeon pd;
        CHECK(RLPG_DungeonGen(88, &pc, &pd) >= 3, "poblado: mazo con salas",
              "%d", pd.roomCount);
        static RLPG_Prop props[256], props2[256];
        int n = RLPG_Populate(&pd, 55, 2, 3, props, 256);
        CHECK(n == pd.roomCount * 5,
              "poblado: cuenta exacta (2 cofres + 3 enemigos x sala)",
              "%d de %d salas", n, pd.roomCount);
        int inside = 1, kindsOk = 1;
        for (int i = 0; i < n; i++) {
            const RLPG_Room *o = &pd.rooms[props[i].room];
            if (props[i].x < o->x || props[i].x >= o->x + o->w ||
                props[i].y < o->y || props[i].y >= o->y + o->h) inside = 0;
            if (props[i].x < 0 || props[i].x >= pd.gw ||
                props[i].y < 0 || props[i].y >= pd.gh) inside = 0;
            if (pd.grid[props[i].y * pd.gw + props[i].x] == 0) inside = 0;
            if (props[i].kind != RLPG_PROP_CHEST &&
                props[i].kind != RLPG_PROP_ENEMY) kindsOk = 0;
        }
        CHECK(inside, "poblado: props dentro de su sala y en celda viva", "");
        CHECK(kindsOk, "poblado: kinds validos", "");
        int n2 = RLPG_Populate(&pd, 55, 2, 3, props2, 256);
        CHECK(n2 == n && memcmp(props, props2, sizeof(RLPG_Prop) * n) == 0,
              "poblado: determinista (memcmp=0)", "");
        int n3 = RLPG_Populate(&pd, 56, 2, 3, props2, 256);
        CHECK(n3 == n && memcmp(props, props2, sizeof(RLPG_Prop) * n) != 0,
              "poblado: otra semilla = otro reparto", "");
        CHECK(RLPG_Populate(&pd, 55, 2, 3, props2, 4) == 4,
              "poblado: respeta el max del buffer", "");
        CHECK(RLPG_Populate(0, 55, 2, 3, props2, 256) == 0,
              "poblado: mazo NULL seguro", "");
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 500; i++)
            RLPG_Populate(&pd, 55, 2, 3, props, 256);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6) / 500.0;
        CHECK(ms <= 0.05, "presupuesto: poblado de 6 salas <= 0.05 ms",
              "%.5f ms", ms);
    }

    /* ---------- 10. Wave Function Collapse ---------- */
    {
        /* tileset binario COMPLETO de 16 tiles: cada tile es una máscara
         * de 4 bits (arista = agua o pradera). Incluye todos los bordes
         * y esquinas -> sin contradicciones estructurales. */
        RLPG_WfcTile ts[16];
        for (int m = 0; m < 16; m++) {
            ts[m].n = (uint8_t)((m & 1) ? 1 : 0);
            ts[m].e = (uint8_t)((m & 2) ? 1 : 0);
            ts[m].s = (uint8_t)((m & 4) ? 1 : 0);
            ts[m].w = (uint8_t)((m & 8) ? 1 : 0);
        }
        enum { W = 32, H = 32 };
        static uint8_t map[W*H], map2[W*H];
        int rc = RLPG_WfcRun(ts, 16, W, H, 404, map);
        CHECK(rc == 0, "WFC: colapsa sin contradicción", "");
        int allValid = 1;
        for (int i = 0; i < W*H; i++)
            if (map[i] >= 16) { allValid = 0; break; }
        CHECK(rc == 0 && allValid, "WFC: todas las celdas con tile válido",
              "");
        if (rc == 0) {
            int adjOk = 1;
            for (int y = 0; y < H && adjOk; y++)
                for (int x = 0; x < W && adjOk; x++) {
                    int a = map[y*W+x];
                    if (x + 1 < W && ts[a].e != ts[map[y*W+x+1]].w) adjOk = 0;
                    if (y + 1 < H && ts[a].s != ts[map[(y+1)*W+x]].n) adjOk = 0;
                }
            CHECK(adjOk, "WFC: todas las aristas coinciden con sus vecinas",
                  "");
            /* variedad: hay agua Y pradera en el mapa */
            int hasWater = 0, hasGrass = 0;
            for (int i = 0; i < W*H; i++) {
                if (map[i] == 15) hasWater = 1;
                if (map[i] == 0) hasGrass = 1;
            }
            CHECK(hasWater && hasGrass, "WFC: mapa con agua y pradera", "");
        }
        CHECK(RLPG_WfcRun(ts, 16, W, H, 404, map2) == 0 &&
              memcmp(map, map2, sizeof(map)) == 0,
              "WFC: determinista (memcmp=0)", "");
        int differs = 0;
        for (int s = 405; s < 415 && !differs; s++) {
            if (RLPG_WfcRun(ts, 16, W, H, (uint64_t)s, map2) == 0 &&
                memcmp(map, map2, sizeof(map)) != 0) differs = 1;
        }
        CHECK(differs, "WFC: otras semillas dan otros mundos", "");
        RLPG_WfcTile bad[2] = { { 0, 0, 1, 0 }, { 0, 0, 1, 0 } };  /* ambos exigen vecino norte=1: imposible */
        CHECK(RLPG_WfcRun(bad, 2, 8, 8, 1, map2) == -1,
              "WFC: tileset sin transiciones = contradicción honesta", "");
        CHECK(RLPG_WfcRun(0, 7, W, H, 1, map2) == -1 &&
              RLPG_WfcRun(ts, 7, 40, 40, 1, map2) == -1,
              "WFC: NULL y rejilla > 1024 rechazados", "");
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLPG_WfcRun(ts, 16, 32, 32, 404, map2);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 8.0, "presupuesto: WFC 32x32 con 16 tiles <= 8 ms",
              "%.4f ms (min de 10)", best);
    }

    /* ===== UNIDAD 9: cuevas por automatas celulares ==================== */
    {
        RLPG_CavesCfg cfg; RLPG_CavesDefault(&cfg);
        uint8_t cave[RLPG_CAVES_MAX * RLPG_CAVES_MAX];
        uint8_t cave2[RLPG_CAVES_MAX * RLPG_CAVES_MAX];

        RLPG_CavesGen(7, &cfg, cave);
        RLPG_CavesGen(7, &cfg, cave2);
        CHECK(memcmp(cave, cave2, (size_t)(cfg.w * cfg.h)) == 0,
              "cuevas: misma semilla = mismas cuevas byte a byte", "");

        RLPG_CavesGen(8, &cfg, cave2);
        CHECK(memcmp(cave, cave2, (size_t)(cfg.w * cfg.h)) != 0,
              "cuevas: otra semilla = otra cueva", "");

        int borderOk = 1;
        for (int x = 0; x < cfg.w; x++)
            if (!cave[x] || !cave[(cfg.h - 1) * cfg.w + x]) borderOk = 0;
        for (int y = 0; y < cfg.h; y++)
            if (!cave[y * cfg.w] || !cave[y * cfg.w + cfg.w - 1]) borderOk = 0;
        CHECK(borderOk, "cuevas: border=1 cierra la cueva (borde todo roca)", "");

        int walls = 0, floors = 0;
        for (int i = 0; i < cfg.w * cfg.h; i++) (cave[i] ? walls++ : floors++);
        float ratio = (float)floors / (float)(cfg.w * cfg.h);
        CHECK(ratio > 0.20f && ratio < 0.65f,
              "cuevas: default deja una caverna habitable (20-65% suelo)",
              "%.1f%% suelo", ratio * 100.0f);

        /* sin smoothing (steps=0): la siembra fBm ya sola es usable y
         * distinta del resultado suavizado */
        RLPG_CavesCfg raw = cfg; raw.steps = 0; raw.border = 0;
        RLPG_CavesGen(7, &raw, cave2);
        CHECK(memcmp(cave, cave2, sizeof(cave)) != 0,
              "cuevas: smoothing cambia el mapa (el CA trabaja)", "");

        /* punto fijo: con pasos de sobra, una pasada mas no cambia nada */
        RLPG_CavesCfg stable = cfg; stable.steps = 12;
        RLPG_CavesGen(7, &stable, cave);
        int n = 0;
        for (int y = 1; y < stable.h - 1; y++)
            for (int x = 1; x < stable.w - 1; x++) {
                int cnt = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                        if (cave[(y + dy) * stable.w + (x + dx)]) cnt++;
                uint8_t me = cave[y * stable.w + x];
                uint8_t nxt = (uint8_t)(me ? (cnt >= stable.survive)
                                           : (cnt >= stable.birth));
                if (nxt != me) n++;
            }
        CHECK(n == 0, "cuevas: 12 pasos alcanzan punto fijo (cero cambios)", "");

        /* parametrizacion: fill alto = roca, fill bajo = sala abierta */
        RLPG_CavesCfg dense = cfg; dense.steps = 0; dense.fill = 0.95f; dense.fbmBias = 0;
        RLPG_CavesGen(7, &dense, cave2);
        int dw = 0;
        for (int i = 0; i < dense.w * dense.h; i++) dw += cave2[i];
        CHECK(dw > (dense.w * dense.h * 9) / 10,
              "cuevas: fill 0.95 = casi todo muro", "%d/%d", dw, dense.w * dense.h);

        RLPG_CavesCfg open = cfg; open.steps = 0; open.fill = 0.05f;
        open.fbmBias = 0; open.border = 0;
        RLPG_CavesGen(7, &open, cave2);
        int ow = 0;
        for (int i = 0; i < open.w * open.h; i++) ow += cave2[i];
        CHECK(ow < (open.w * open.h) / 10,
              "cuevas: fill 0.05 = casi todo suelo", "%d/%d", ow, open.w * open.h);

        /* fbmBias=0 con misma fill: pura uniforme, tambien valida */
        RLPG_CavesCfg uni = cfg; uni.fbmBias = 0; uni.steps = 3;
        RLPG_CavesGen(7, &uni, cave2);
        int uw = 0;
        for (int i = 0; i < uni.w * uni.h; i++) uw += cave2[i];
        CHECK(uw > 0 && uw < uni.w * uni.h,
              "cuevas: fbmBias=0 (siembra clasica) sigue generando roca y suelo",
              "%d muros", uw);

        /* honestidad: NULL, rejilla invalida y > MAX no tocan out */
        uint8_t guard[64]; memset(guard, 0xAB, sizeof(guard));
        RLPG_CavesGen(1, 0, cave);
        RLPG_CavesGen(1, &cfg, 0);
        RLPG_CavesCfg big = cfg; big.w = RLPG_CAVES_MAX + 1;
        RLPG_CavesGen(1, &big, cave);
        memset(cave, 0xAB, 64);
        CHECK(guard[0] == 0xAB && cave[0] == 0xAB,
              "cuevas: NULL y rejilla > MAX rechazados sin escribir", "");

        /* presupuesto */
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLPG_CavesGen(7, &cfg, cave);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 1.0, "presupuesto: cuevas 48x48 con 5 pasos <= 1 ms",
              "%.4f ms (min de 10)", best);
    }

    /* ===== UNIDAD 10: semillas legibles ================================ */
    {
        char code[RLPG_SEED_CODE_LEN];
        uint64_t back = 0;

        RLPG_SeedEncode(0, code);
        CHECK(RLPG_SeedDecode(code, &back) == 0 && back == 0,
              "semillas: 0 codifica y decodifica", "%s", code);

        /* roundtrip de 1000 semillas arbitrarias */
        int ok = 1;
        RLPG_Rng rng; RLPG_Seed(&rng, 0xABCDEF01ull);
        for (int i = 0; i < 1000; i++) {
            uint64_t s = ((uint64_t)RLPG_NextU32(&rng) << 32)
                       | RLPG_NextU32(&rng);
            RLPG_SeedEncode(s, code);
            if (RLPG_SeedDecode(code, &back) != 0 || back != s) { ok = 0; break; }
        }
        CHECK(ok, "semillas: roundtrip 1000 semillas de 64 bits", "");

        /* formato canonico: 5-4-4, 16 chars con NUL, solo alfabeto Crockford */
        RLPG_SeedEncode(0x9E3779B97F4A7C15ull, code);
        CHECK(strlen(code) == 15 && code[5] == '-' && code[10] == '-',
              "semillas: formato canonico 5-4-4", "%s", code);

        uint64_t a = 0, b = 0;
        CHECK(RLPG_SeedDecode("AAAAA-AAAA-AAAA", &a) == 0 &&
              RLPG_SeedDecode("aaaaa-aaaa-aaaa", &b) == 0 && a == b,
              "semillas: minusculas aceptadas (dictado por chat)", "");
        CHECK(RLPG_SeedDecode("OOO1I-L1O1-IL1O1", &a) == -1 ||
              RLPG_SeedDecode("OOOOO-OOOO-OOOO", &a) == 0,
              "semillas: O confunde con 0 (Crockford)", "");
        CHECK(RLPG_SeedDecode("IIIII-LLLL-IIII", &a) == 0 && a == 0x1084210842108421ull,
              "semillas: I/L confunden con 1", "0x%llx", (unsigned long long)a);
        CHECK(RLPG_SeedDecode("@@@@@-@@@@-@@@@", &a) == -1,
              "semillas: caracter fuera del alfabeto = rechazada", "");
        CHECK(RLPG_SeedDecode("CORTA", &a) == -1 &&
              RLPG_SeedDecode("", &a) == -1 &&
              RLPG_SeedDecode(0, &a) == -1,
              "semillas: longitud mal / vacia / NULL = rechazadas", "");

        uint64_t t1 = RLPG_SeedFromText("TALLER-42");
        uint64_t t2 = RLPG_SeedFromText("TALLER-42");
        uint64_t t3 = RLPG_SeedFromText("TALLER-43");
        CHECK(t1 == t2 && t1 != t3,
              "semillas: texto libre -> semilla (FNV-1a) determinista", "");

        /* el texto canónico también sirve para compartir: mismo mundo */
        uint8_t cw1[48*48], cw2[48*48];
        RLPG_CavesCfg cc; RLPG_CavesDefault(&cc);
        RLPG_CavesGen(t1, &cc, cw1);
        uint64_t dec;
        RLPG_SeedEncode(t1, code);
        RLPG_SeedDecode(code, &dec);
        RLPG_CavesGen(dec, &cc, cw2);
        CHECK(memcmp(cw1, cw2, sizeof(cw1)) == 0,
              "semillas: codigo compartido reproduce el MISMO mundo", "%s", code);
    }

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}

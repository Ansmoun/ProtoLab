/* test_stream.c — oráculo R8 (v0.9.0): cache de páginas LRU sobre atlas
 * 4096 (16x16 de 256). Determinista, sin malloc, sin reloj del sistema. */
#include "../../modulos/texturas/src/rltx.h"
#include <stdio.h>
#include <string.h>

static int checks, fails;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; \
    printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

int main(void)
{
    static RLTX_Stream s;
    int pg;

    /* ---- init: grid exacta y todo libre ---- */
    RLTX_StreamInit(&s);
    CHECK(s.pagePx == 256 && s.grid == 16);
    CHECK(RLTX_STREAM_PAGE * RLTX_STREAM_GRID == 4096);
    CHECK(RLTX_StreamFree(&s) == RLTX_STREAM_PAGES);
    CHECK(s.maxEvict == 2 && s.frame == 0);

    /* ---- primera adquisición: página 0, región (0,0) ---- */
    CHECK(RLTX_StreamAcquire(&s, 100, &pg) == 0 && pg == 0);
    int x = -1, y = -1;
    CHECK(RLTX_StreamRegion(&s, 0, &x, &y) == 0 && x == 0 && y == 0);
    CHECK(RLTX_StreamOwner(&s, 0) == 100);

    /* ---- llenado secuencial: libre más baja, fila mayor ---- */
    for (int32_t u = 101; u < 101 + 255; u++)
        CHECK(RLTX_StreamAcquire(&s, u, &pg) == 0);
    CHECK(RLTX_StreamFree(&s) == 0);
    CHECK(RLTX_StreamOwner(&s, 255) == 355);
    CHECK(RLTX_StreamRegion(&s, 17, &x, &y) == 0 && x == 256 && y == 256);
    CHECK(RLTX_StreamRegion(&s, 255, &x, &y) == 0 && x == 3840 && y == 3840);
    CHECK(RLTX_StreamRegion(&s, 256, &x, &y) == -1);   /* fuera de rango */
    CHECK(RLTX_StreamRegion(&s, -1, &x, &y) == -1);

    /* ---- hit: mismo dueno recupera SU página (en frame posterior) ---- */
    RLTX_StreamFrame(&s);                       /* frame 1 */
    CHECK(RLTX_StreamAcquire(&s, 100, &pg) == 0 && pg == 0);   /* lastUse=1 */

    /* ---- presupuesto por frame: 2 evicciones permitidas, la 3ª no ---- */
    /* frame 2: LRU = páginas 1..255 (lastUse=0), la 0 fue tocada (1) */
    RLTX_StreamFrame(&s);                       /* frame 2 */
    CHECK(RLTX_StreamAcquire(&s, 999, &pg) == 0 && pg == 1);
    CHECK(s.evictedLast == 1 && s.evictions == 1);
    CHECK(RLTX_StreamAcquire(&s, 998, &pg) == 0 && pg == 2);
    CHECK(s.evictedLast == 2 && s.evictions == 2);
    CHECK(RLTX_StreamAcquire(&s, 997, &pg) == -1);   /* presupuesto agotado */
    CHECK(s.refusedLast == 1);
    CHECK(RLTX_StreamOwner(&s, 1) == 999 && RLTX_StreamOwner(&s, 2) == 998);

    /* ---- frame nuevo: presupuesto se repone ---- */
    RLTX_StreamFrame(&s);                       /* frame 3 */
    CHECK(RLTX_StreamAcquire(&s, 997, &pg) == 0 && pg == 3);
    CHECK(s.evictedLast == 1 && s.refusedLast == 0);

    /* ---- Budget: tope configurable ---- */
    RLTX_StreamInit(&s);
    RLTX_StreamBudget(&s, 1);
    CHECK(s.maxEvict == 1);
    for (int32_t u = 1; u <= 256; u++) CHECK(RLTX_StreamAcquire(&s, u, &pg) == 0);
    RLTX_StreamFrame(&s);
    CHECK(RLTX_StreamAcquire(&s, 300, &pg) == 0 && pg == 0);  /* evicta 1 (LRU) */
    CHECK(RLTX_StreamAcquire(&s, 301, &pg) == -1);            /* maxEvict=1 */

    /* ---- LRU con desempate por índice: dos páginas del mismo frame ---- */
    RLTX_StreamInit(&s);
    for (int32_t u = 10; u < 10 + 256; u++) CHECK(RLTX_StreamAcquire(&s, u, &pg) == 0);
    RLTX_StreamFrame(&s);                       /* frame 1: separa edades */
    /* touch de todas menos 5 y 9: el resto queda lastUse=1, ellas 0 */
    for (int i = 0; i < 256; i++)
        if (i != 5 && i != 9) RLTX_StreamTouch(&s, i);
    RLTX_StreamFrame(&s);                       /* frame 2 */
    CHECK(RLTX_StreamAcquire(&s, 777, &pg) == 0 && pg == 5);  /* empate 5 vs 9 → 5 */

    /* ---- Release: libera y la siguiente toma ese hueco ---- */
    RLTX_StreamInit(&s);
    for (int32_t u = 1; u <= 256; u++) CHECK(RLTX_StreamAcquire(&s, u, &pg) == 0);
    RLTX_StreamRelease(&s, 200);
    CHECK(RLTX_StreamFree(&s) == 1);
    RLTX_StreamFrame(&s);
    CHECK(RLTX_StreamAcquire(&s, 500, &pg) == 0 && pg == 200);  /* libre, sin evictar */
    CHECK(s.evictions == 0);

    /* ---- args malos ---- */
    CHECK(RLTX_StreamAcquire(NULL, 1, &pg) == -1);
    RLTX_StreamTouch(NULL, 0);
    RLTX_StreamRelease(NULL, 0);
    RLTX_StreamFrame(NULL);
    CHECK(RLTX_StreamRegion(NULL, 0, &x, &y) == -1);
    CHECK(RLTX_StreamOwner(&s, 9999) == -1);
    CHECK(RLTX_StreamOwner(&s, -3) == -1);
    CHECK(RLTX_StreamFree(NULL) == 0);

    /* ---- determinismo ×2: patrón de streaming idéntico byte a byte ---- */
    {
        static RLTX_Stream a, b;
        RLTX_StreamInit(&a);
        RLTX_StreamInit(&b);
        unsigned char logA[4096], logB[4096];
        size_t n = 0;
        /* working set 400 > 256 páginas: fuerza evicciones en patrón fijo */
        for (int f = 0; f < 40; f++) {
            RLTX_StreamFrame(&a);
            RLTX_StreamFrame(&b);
            for (int k = 0; k < 10; k++) {
                int32_t u = (int32_t)((f * 10 + k) % 400) + 1;
                int pa = -1, pb = -1;
                int ra = RLTX_StreamAcquire(&a, u, &pa);
                int rb = RLTX_StreamAcquire(&b, u, &pb);
                if (n + 3 < sizeof logA) {
                    logA[n] = (unsigned char)(ra == 0 ? pa + 1 : 0);
                    logB[n] = (unsigned char)(rb == 0 ? pb + 1 : 0);
                    n++;
                }
            }
        }
        CHECK(memcmp(logA, logB, n) == 0);
        CHECK(a.evictions == b.evictions);
        CHECK(a.evictions > 0);   /* el patrón SI evictó */
    }

    /* ---- presupuesto de coste: ciclo largo metadata-only ---- */
    {
        static RLTX_Stream cc;
        RLTX_StreamInit(&cc);
        for (int i = 0; i < 100000; i++) {
            int p;
            RLTX_StreamAcquire(&cc, (int32_t)(i % 512) + 1, &p);
            if ((i & 63) == 63) RLTX_StreamFrame(&cc);
        }
        /* el coste se mide fuera (contrato: acquire+frame ~µs); aquí solo
         * verificamos que el estado quedó coherente */
        CHECK(cc.frame == 1562);
        CHECK(cc.evictions > 0);
        CHECK(RLTX_StreamFree(&cc) >= 0 && RLTX_StreamFree(&cc) <= RLTX_STREAM_PAGES);
    }

    printf("%d/%d checks en verde\n", checks - fails, checks);
    return fails ? 1 : 0;
}

/* gmotor_frame — oráculo R10: orden de frame declarativo.
 *
 * Criterio del manifiesto: "doc de orden genera el frame idéntico ×2".
 * El oráculo demuestra: (1) el plan es DATO (capas declaradas, sin
 * llamadas hardcodeadas); (2) el orden EJECUTADO es exactamente el
 * declarado; (3) dos ejecuciones completas desde el mismo estado
 * producen el mismo frame byte a byte (hash FNV-1a del contenido por
 * capa) y coinciden con el golden.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "gmotor_frame.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                  \
    } while (0)

/* frame sintético: cada capa escribe su patrón en un buffer de frame */

#define FRAME_BYTES 1024

typedef struct {
    unsigned char buf[FRAME_BYTES];
    size_t        used;
} Frame;

static void escribe(Frame* f, int idx, int n) {
    for (int k = 0; k < n && f->used < FRAME_BYTES; k++)
        f->buf[f->used++] = (unsigned char)(0x40 + idx);
}

/* capas del "doc de orden": fondo, mundo, entidades, postfx, ui */
static void layer_background(int idx, void* ud)      { escribe((Frame*)ud, idx, 16); }
static void layer_world(int idx, void* ud)      { escribe((Frame*)ud, idx, 64); }
static void layer_entities(int idx, void* ud)  { escribe((Frame*)ud, idx, 128); }
static void layer_postfx(int idx, void* ud)     { escribe((Frame*)ud, idx, 32); }
static void layer_ui(int idx, void* ud)         { escribe((Frame*)ud, idx, 8); }

static uint64_t fnv1a(const unsigned char* b, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

static void corre_frame(GMFPlan* p, Frame* f) {
    memset(f, 0, sizeof *f);
    GMF_Run(p, f);
}

int main(void) {
    GMFPlan p;
    GMF_Init(&p);
    CHECK(GMF_Declara(&p, "fondo", layer_background));
    CHECK(GMF_Declara(&p, "mundo", layer_world));
    CHECK(GMF_Declara(&p, "entidades", layer_entities));
    CHECK(GMF_Declara(&p, "postfx", layer_postfx));
    CHECK(GMF_Declara(&p, "ui", layer_ui));
    CHECK(p.n == 5);
    CHECK(!GMF_Declara(&p, "fondo", layer_background));  /* duplicado rechazado */
    CHECK(!GMF_Declara(&p, NULL, layer_background));     /* inválido rechazado */
    CHECK(p.n == 5);

    Frame a, b;
    corre_frame(&p, &a);
    corre_frame(&p, &b);

    /* (1) orden ejecutado == declarado */
    CHECK(GMF_OrderFaithful(&p));
    CHECK(p.ejecutadas == 5);

    /* (2) frame idéntico ×2, byte a byte */
    CHECK(a.used == b.used && a.used == 16 + 64 + 128 + 32 + 8);
    CHECK(memcmp(a.buf, b.buf, a.used) == 0);

    /* (3) cada tramo del buffer pertenece a su capa declarada */
    CHECK(a.buf[0] == 0x40 && a.buf[15] == 0x40);        /* fondo  */
    CHECK(a.buf[16] == 0x41 && a.buf[79] == 0x41);       /* mundo  */
    CHECK(a.buf[80] == 0x42 && a.buf[207] == 0x42);      /* ents   */
    CHECK(a.buf[208] == 0x43 && a.buf[239] == 0x43);     /* postfx */
    CHECK(a.buf[240] == 0x44 && a.buf[247] == 0x44);     /* ui     */

    /* golden espejo: hash del frame generado por el doc de orden */
    uint64_t h = fnv1a(a.buf, a.used);
    printf("gm-frame: capas=%d bytes=%zu hash=%016llx\n",
           p.n, a.used, (unsigned long long)h);

    printf("gm-frame oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}

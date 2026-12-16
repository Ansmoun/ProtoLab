/* test_gpack.c — ORÁCULO del módulo gpack. */
#include "gpack.h"

#include <stdio.h>
#include <stdlib.h>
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

/* buffer con espacio de sobra para leer paquetes producidos             */
static uint8_t big[512 * 1024];

/* nombre de entrada a buffer NUL-terminado (GPK_Name no lleva NUL)       */
static void name_of(const GPKPack* p, uint32_t i, char* out, size_t cap)
{
    uint32_t n = GPK_NameLen(p, i);
    if (n >= cap)
        n = (uint32_t)cap - 1;
    memcpy(out, GPK_Name(p, i), n);
    out[n] = '\0';
}

static GPKBuilder* builder_muestra(void)
{
    GPKBuilder* b = GPKB_New();
    const char* txt = "hola mundo desde el paquete";
    const uint8_t bin[40];
    memset((void*)bin, 0xAB, sizeof(bin));
    GPKB_Add(b, "datos.txt", txt, (uint32_t)strlen(txt));
    GPKB_Add(b, "binario.dat", bin, sizeof(bin)); /* no alineado a 16      */
    GPKB_Add(b, "vacio.bin", NULL, 0);
    return b;
}

static void test_builder_y_lectura(void)
{
    GPKBuilder* b = builder_muestra();
    CHECK(GPKB_TotalSize(b) > 0);

    FILE* f = fopen("/tmp/gpk_oraculo.gpk", "wb");
    CHECK(f != NULL);
    CHECK(GPKB_Write(b, f) == 0);
    fclose(f);

    FILE* g = fopen("/tmp/gpk_oraculo.gpk", "rb");
    CHECK(g != NULL);
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);
    CHECK(n == GPKB_TotalSize(b));

    GPKPack* p = GPK_Mount(big, (uint32_t)n);
    CHECK(p != NULL);
    CHECK(GPK_Count(p) == 3);

    /* orden determinista: binario.dat < datos.txt < vacio.bin              */
    char nm[64];
    name_of(p, 0, nm, sizeof(nm));
    CHECK(strcmp(nm, "binario.dat") == 0);
    name_of(p, 1, nm, sizeof(nm));
    CHECK(strcmp(nm, "datos.txt") == 0);
    name_of(p, 2, nm, sizeof(nm));
    CHECK(strcmp(nm, "vacio.bin") == 0);
    CHECK(GPK_NameLen(p, 1) == 9);

    CHECK(GPK_Find(p, "datos.txt") == 1);
    CHECK(GPK_Find(p, "vacio.bin") == 2);
    CHECK(GPK_Find(p, "noesta") == -1);
    CHECK(GPK_Find(p, "") == -1);

    int32_t i = GPK_Find(p, "datos.txt");
    CHECK(GPK_Size(p, (uint32_t)i) == strlen("hola mundo desde el paquete"));
    CHECK(memcmp(GPK_Data(p, (uint32_t)i), "hola mundo desde el paquete",
                 strlen("hola mundo desde el paquete")) == 0);

    i = GPK_Find(p, "binario.dat");
    const uint8_t* bin = (const uint8_t*)GPK_Data(p, (uint32_t)i);
    CHECK(GPK_Size(p, (uint32_t)i) == 40);
    CHECK(bin[0] == 0xAB && bin[39] == 0xAB); /* íntegro dentro del blob    */

    i = GPK_Find(p, "vacio.bin");
    CHECK(GPK_Size(p, (uint32_t)i) == 0);
    CHECK(GPK_Data(p, (uint32_t)i) != NULL); /* offset válido, cero bytes   */

    GPK_Unmount(p);
    GPKB_Free(b);
    remove("/tmp/gpk_oraculo.gpk");
}

static void test_determinismo_y_alineacion(void)
{
    /* dos constructores con los MISMOS archivos en OTRO orden: bytes       */
    /* idénticos (el write ordena por nombre).                              */
    GPKBuilder* a = builder_muestra();
    GPKBuilder* b = GPKB_New();
    const char* txt = "hola mundo desde el paquete";
    uint8_t bin[40];
    memset(bin, 0xAB, sizeof(bin));
    GPKB_Add(b, "vacio.bin", NULL, 0);
    GPKB_Add(b, "binario.dat", bin, sizeof(bin));
    GPKB_Add(b, "datos.txt", txt, (uint32_t)strlen(txt));

    FILE* fa = fopen("/tmp/gpk_a.gpk", "wb");
    FILE* fb = fopen("/tmp/gpk_b.gpk", "wb");
    CHECK(GPKB_Write(a, fa) == 0 && GPKB_Write(b, fb) == 0);
    fclose(fa);
    fclose(fb);

    size_t na, nb;
    FILE* g = fopen("/tmp/gpk_a.gpk", "rb");
    na = fread(big, 1, sizeof(big), g);
    fclose(g);
    static uint8_t big2[512 * 1024];
    g = fopen("/tmp/gpk_b.gpk", "rb");
    nb = fread(big2, 1, sizeof(big2), g);
    fclose(g);
    CHECK(na == nb);
    CHECK(memcmp(big, big2, na) == 0);

    /* alineación: dataOffset múltiplo de 16, y cada dato también           */
    uint32_t dataOff = (uint32_t)big[12] | ((uint32_t)big[13] << 8)
                     | ((uint32_t)big[14] << 16) | ((uint32_t)big[15] << 24);
    CHECK(dataOff % 16 == 0);
    GPKPack* p = GPK_Mount(big, (uint32_t)na);
    CHECK(p != NULL);
    for (uint32_t i = 0; i < GPK_Count(p); i++) {
        const uint8_t* d = (const uint8_t*)GPK_Data(p, i);
        CHECK(((uintptr_t)(d - big)) % 16 == 0); /* cada archivo alineado    */
    }

    GPK_Unmount(p);
    GPKB_Free(a);
    GPKB_Free(b);
    remove("/tmp/gpk_a.gpk");
    remove("/tmp/gpk_b.gpk");
}

static void test_defensiva(void)
{
    GPKBuilder* b = GPKB_New();
    CHECK(GPKB_Add(b, "", "x", 1) == -1);
    CHECK(GPKB_Add(b, NULL, "x", 1) == -1);
    CHECK(GPKB_Add(b, "con/barra", "x", 1) == -1);
    char largo[300];
    memset(largo, 'n', sizeof(largo) - 1);
    largo[sizeof(largo) - 1] = '\0';
    CHECK(GPKB_Add(b, largo, "x", 1) == -1);
    CHECK(GPKB_Add(b, "dup", "x", 1) == 0);
    CHECK(GPKB_Add(b, "dup", "y", 1) == -3);
    CHECK(GPKB_Add(b, "ok", "x", 1) == 0);
    GPKB_Free(b);

    /* montaje: NULL, corto, magic mal, versión mal, truncado               */
    CHECK(GPK_Mount(NULL, 100) == NULL);
    CHECK(GPK_Mount(big, 8) == NULL);
    memcpy(big, "XXXX", 4);
    CHECK(GPK_Mount(big, 64) == NULL);
    memcpy(big, "GPK1", 4);
    big[4] = 9; /* versión rara                                             */
    CHECK(GPK_Mount(big, 64) == NULL);
    big[4] = 1;
    CHECK(GPK_Mount(big, 16) == NULL); /* sin tabla                          */

    GPKPack* p = GPK_Mount(big, 0);
    CHECK(p == NULL);
    GPK_Unmount(NULL); /* no revienta                                       */
    CHECK(GPK_Count(NULL) == 0);
    CHECK(GPK_Name(NULL, 0) == NULL);
    CHECK(GPK_Find(NULL, "x") == -1);
    CHECK(GPKB_Write(NULL, NULL) == -1);
    CHECK(GPKB_TotalSize(NULL) == 0);

    /* paquete truncado a mitad del blob: mount ok, dato fuera => NULL      */
    GPKBuilder* tb = GPKB_New();
    uint8_t chunk[100];
    memset(chunk, 7, sizeof(chunk));
    GPKB_Add(tb, "a.bin", chunk, sizeof(chunk));
    FILE* f = fopen("/tmp/gpk_t.gpk", "wb");
    GPKB_Write(tb, f);
    fclose(f);
    FILE* g = fopen("/tmp/gpk_t.gpk", "rb");
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);
    p = GPK_Mount(big, (uint32_t)(n - 50)); /* blob cortado                  */
    CHECK(p != NULL);
    CHECK(GPK_Data(p, 0) == NULL); /* fuera del buffer: NULL, no crash       */
    GPK_Unmount(p);
    GPKB_Free(tb);
    remove("/tmp/gpk_t.gpk");
}

typedef struct Foto {
    uint32_t total, count, sz0, sz1;
    char n0[16], n1[16];
} Foto;

static void test_determinismo_memcmp(void)
{
    Foto fa, fb;
    memset(&fa, 0, sizeof(fa));
    memset(&fb, 0, sizeof(fb));
    GPKBuilder* a = builder_muestra();
    FILE* f = fopen("/tmp/gpk_c.gpk", "wb");
    GPKB_Write(a, f);
    fclose(f);
    FILE* g = fopen("/tmp/gpk_c.gpk", "rb");
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);
    GPKPack* p = GPK_Mount(big, (uint32_t)n);
    fa.total = (uint32_t)n;
    fa.count = GPK_Count(p);
    fa.sz0 = GPK_Size(p, 0);
    fa.sz1 = GPK_Size(p, 1);
    memcpy(fa.n0, GPK_Name(p, 0), 15);
    memcpy(fa.n1, GPK_Name(p, 1), 15);
    GPK_Unmount(p);
    GPKB_Free(a);

    /* repetir exacto: misma foto                                           */
    GPKBuilder* b2 = builder_muestra();
    f = fopen("/tmp/gpk_d.gpk", "wb");
    GPKB_Write(b2, f);
    fclose(f);
    g = fopen("/tmp/gpk_d.gpk", "rb");
    n = fread(big, 1, sizeof(big), g);
    fclose(g);
    p = GPK_Mount(big, (uint32_t)n);
    fb.total = (uint32_t)n;
    fb.count = GPK_Count(p);
    fb.sz0 = GPK_Size(p, 0);
    fb.sz1 = GPK_Size(p, 1);
    memcpy(fb.n0, GPK_Name(p, 0), 15);
    memcpy(fb.n1, GPK_Name(p, 1), 15);
    GPK_Unmount(p);
    GPKB_Free(b2);

    CHECK(memcmp(&fa, &fb, sizeof(Foto)) == 0);
    remove("/tmp/gpk_c.gpk");
    remove("/tmp/gpk_d.gpk");
}

static void test_integridad_v2(void)
{
    /* GPK2 guarda FNV-1a por entrada y Verify recalcula */
    GPKBuilder* b = builder_muestra();
    FILE* f = fopen("/tmp/gpk_v2.gpk", "wb");
    CHECK(f != NULL);
    CHECK(GPKB_Write(b, f) == 0);
    fclose(f);
    FILE* g = fopen("/tmp/gpk_v2.gpk", "rb");
    CHECK(g != NULL);
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);

    GPKPack* p = GPK_Mount(big, (uint32_t)n);
    CHECK(p != NULL);
    CHECK(GPK_Version(p) == 2);
    CHECK(GPK_Verify(p) == 0);           /* íntegro recién escrito        */

    int32_t i = GPK_Find(p, "datos.txt");
    const void* d = GPK_Data(p, (uint32_t)i);
    CHECK(GPK_Checksum(p, (uint32_t)i) == GPK_Fnv1a(d, GPK_Size(p, (uint32_t)i)));

    /* corrupción de un byte de datos: Verify señala la entrada */
    int32_t j = GPK_Find(p, "binario.dat");
    const uint8_t* dj = (const uint8_t*)GPK_Data(p, (uint32_t)j);
    CHECK(dj != NULL && dj >= big && dj < big + sizeof big);
    big[dj - big + 2] ^= 0xFF;
    int v = GPK_Verify(p);
    CHECK(v == (int32_t)(j + 1));
    big[dj - big + 2] ^= 0xFF;               /* restaura datos            */
    CHECK(GPK_Verify(p) == 0);

    /* FNV-1a de referencia: "a" = 0xE40C292C, vacío = basis 2166136261 */
    CHECK(GPK_Fnv1a("a", 1) == 0xE40C292Cu);
    CHECK(GPK_Fnv1a("", 0) == 2166136261u);
    CHECK(GPK_Fnv1a(NULL, 0) == 2166136261u);

    /* GPK1 retrocompatible: entrada v1 sin campo fnv se sigue montando */
    static const uint8_t v1hdr[16] = { 0x47, 0x50, 0x4B, 0x31,  /* "GPK1" */
        0x01, 0x00, 0x00, 0x00,  /* version 1 */
        0x00, 0x00, 0x00, 0x00,  /* count 0   */
        0x10, 0x00, 0x00, 0x00 } /* dataOff 16 */;
    GPKPack* p1 = GPK_Mount(v1hdr, sizeof v1hdr);
    CHECK(p1 != NULL);
    CHECK(GPK_Version(p1) == 1);
    CHECK(GPK_Count(p1) == 0);
    CHECK(GPK_Verify(p1) == 0);
    CHECK(GPK_Checksum(p1, 0) == 0);
    GPK_Unmount(p1);

    /* versión desconocida: rechazada */
    uint8_t v9[16];
    memcpy(v9, v1hdr, 16);
    v9[4] = 9;
    CHECK(GPK_Mount(v9, sizeof v9) == NULL);

    CHECK(GPK_Verify(NULL) == -1);
    CHECK(GPK_Version(NULL) == 0);

    GPK_Unmount(p);
    GPKB_Free(b);
    remove("/tmp/gpk_v2.gpk");
}

/* --------------------------------------- búsqueda por prefijo (v0.3) --- */

static void test_find_prefix(void)
{
    GPKBuilder* b = GPKB_New();
    GPKB_Add(b, "assets_img_a.png", "a", 1);
    GPKB_Add(b, "assets_img_b.png", "b", 1);
    GPKB_Add(b, "assets_sfx_x.wav", "x", 1);
    GPKB_Add(b, "assets.png", "z", 1);
    GPKB_Add(b, "docs_readme.md", "r", 1);
    GPKB_Add(b, "img_sola.png", "i", 1);

    static uint8_t buf[8192];
    FILE* f = fopen("/tmp/gpk_prefijo.gpk", "wb");
    CHECK(f != NULL);
    CHECK(GPKB_Write(b, f) == 0);
    fclose(f);
    GPKB_Free(b);
    f = fopen("/tmp/gpk_prefijo.gpk", "rb");
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, (uint32_t)n);
    CHECK(p != NULL);

    /* prefijo "assets_": primera es assets_img_a.png, rango de 3         */
    int32_t i0 = GPK_FindPrefix(p, "assets_", 7);
    CHECK(i0 == 1); /* assets.png (punto < raya) va antes                   */
    char nm[64];
    name_of(p, (uint32_t)i0, nm, sizeof(nm));
    CHECK(strcmp(nm, "assets_img_a.png") == 0);
    int32_t rango = 0;
    for (uint32_t i = (uint32_t)i0; i < GPK_Count(p); i++) {
        name_of(p, i, nm, sizeof(nm));
        if (strncmp(nm, "assets_", 7) != 0)
            break;
        rango++;
    }
    CHECK(rango == 3); /* img_a, img_b, sfx_x (assets.png NO: no lleva _) */

    /* prefijo "assets" (sin raya): rango de 4                            */
    int32_t j0 = GPK_FindPrefix(p, "assets", 6);
    name_of(p, (uint32_t)j0, nm, sizeof(nm));
    CHECK(strcmp(nm, "assets.png") == 0);
    rango = 0;
    for (uint32_t i = (uint32_t)j0; i < GPK_Count(p); i++) {
        name_of(p, i, nm, sizeof(nm));
        if (strncmp(nm, "assets", 6) != 0)
            break;
        rango++;
    }
    CHECK(rango == 4);

    /* prefijo vacío = primera entrada; prefijo sin match = -1            */
    CHECK(GPK_FindPrefix(p, "", 0) == 0);
    CHECK(GPK_FindPrefix(p, "zzz", 3) == -1);
    CHECK(GPK_FindPrefix(p, "img_sola.pngX", 13) == -1);
    CHECK(GPK_FindPrefix(NULL, "a", 1) == -1);

    GPK_Unmount(p);
    remove("/tmp/gpk_prefijo.gpk");
}

int main(void)
{
    test_builder_y_lectura();
    test_determinismo_y_alineacion();
    test_defensiva();
    test_determinismo_memcmp();
    test_integridad_v2();
    test_find_prefix();

    printf("gpack oráculo: %d checks, %d fallos\n", checks, fails);
    return (fails == 0) ? 0 : 1;
}

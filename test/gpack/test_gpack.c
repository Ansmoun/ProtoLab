/* test_gpack.c — ORÁCULO del módulo gpack sobre gtest (framework de la casa).
 * Migración F0: mismos escenarios que el oráculo clásico, ahora
 * contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode decide).
 * NUEVO en F0: golden byte a byte del paquete de muestra en disco. */
#include "gpack.h"
#include "gtest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static void test_builder_and_lectura(GTTester* t)
{
    GPKBuilder* b = builder_muestra();
    GT_Check(t, GPKB_TotalSize(b) > 0, "TotalSize > 0");

    FILE* f = fopen("/tmp/gpk_oracle.gpk", "wb");
    GT_Check(t, f != NULL, "abrir salida");
    GT_CheckEqI64(t, GPKB_Write(b, f), 0, "escritura ok");
    fclose(f);

    FILE* g = fopen("/tmp/gpk_oracle.gpk", "rb");
    GT_Check(t, g != NULL, "reabrir paquete");
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);
    GT_CheckEqU64(t, n, GPKB_TotalSize(b), "escrito == presupuestado");

    GPKPack* p = GPK_Mount(big, (uint32_t)n);
    GT_Check(t, p != NULL, "montaje");
    GT_CheckEqU64(t, GPK_Count(p), 3, "3 entradas");

    /* orden determinista: binario.dat < datos.txt < vacio.bin              */
    char nm[64];
    name_of(p, 0, nm, sizeof(nm));
    GT_Check(t, strcmp(nm, "binario.dat") == 0, "orden: binario.dat");
    name_of(p, 1, nm, sizeof(nm));
    GT_Check(t, strcmp(nm, "datos.txt") == 0, "orden: datos.txt");
    name_of(p, 2, nm, sizeof(nm));
    GT_Check(t, strcmp(nm, "vacio.bin") == 0, "orden: vacio.bin");
    GT_CheckEqU64(t, GPK_NameLen(p, 1), 9, "len de datos.txt");

    GT_CheckEqI64(t, GPK_Find(p, "datos.txt"), 1, "find datos.txt");
    GT_CheckEqI64(t, GPK_Find(p, "vacio.bin"), 2, "find vacio.bin");
    GT_CheckEqI64(t, GPK_Find(p, "noesta"), -1, "no está: -1");
    GT_CheckEqI64(t, GPK_Find(p, ""), -1, "vacío: -1");

    int32_t i = GPK_Find(p, "datos.txt");
    GT_CheckEqU64(t, GPK_Size(p, (uint32_t)i),
                  (uint32_t)strlen("hola mundo desde el paquete"),
                  "tamaño del texto");
    GT_Check(t, memcmp(GPK_Data(p, (uint32_t)i), "hola mundo desde el paquete",
                       strlen("hola mundo desde el paquete")) == 0,
             "bytes del texto íntegros");

    i = GPK_Find(p, "binario.dat");
    const uint8_t* bin = (const uint8_t*)GPK_Data(p, (uint32_t)i);
    GT_CheckEqU64(t, GPK_Size(p, (uint32_t)i), 40, "tamaño del binario");
    GT_Check(t, bin[0] == 0xAB && bin[39] == 0xAB, "binario íntegro en blob");

    i = GPK_Find(p, "vacio.bin");
    GT_CheckEqU64(t, GPK_Size(p, (uint32_t)i), 0, "entrada vacía: size 0");
    GT_Check(t, GPK_Data(p, (uint32_t)i) != NULL, "entrada vacía: offset válido");

    GPK_Unmount(p);
    GPKB_Free(b);
    remove("/tmp/gpk_oracle.gpk");
}

static void test_golden_package(GTTester* t)
{
    /* golden byte a byte del paquete de muestra: el formato es contrato */
    GPKBuilder* b = builder_muestra();
    FILE* f = fopen("/tmp/gpk_golden.gpk", "wb");
    GT_Check(t, f != NULL, "abrir golden");
    GT_CheckEqI64(t, GPKB_Write(b, f), 0, "escribir golden");
    fclose(f);
    GPKB_Free(b);
    FILE* g = fopen("/tmp/gpk_golden.gpk", "rb");
    GT_Check(t, g != NULL, "releer golden");
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);
    GT_Golden(t, "../../test/gpack/golden/paquete_muestra_v1.bin", big, n);
    remove("/tmp/gpk_golden.gpk");
}

static void test_determinism_and_alineacion(GTTester* t)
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
    GT_CheckEqI64(t, GPKB_Write(a, fa), 0, "escritura A");
    GT_CheckEqI64(t, GPKB_Write(b, fb), 0, "escritura B (orden distinto)");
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
    GT_CheckEqU64(t, na, nb, "mismo tamaño");
    GT_CheckBytes(t, big, big2, na, "paquetes IDÉNTICOS byte a byte");

    /* alineación: dataOffset múltiplo de 16, y cada dato también           */
    uint32_t dataOff = (uint32_t)big[12] | ((uint32_t)big[13] << 8)
                     | ((uint32_t)big[14] << 16) | ((uint32_t)big[15] << 24);
    GT_Check(t, dataOff % 16 == 0, "dataOffset alineado a 16");
    GPKPack* p = GPK_Mount(big, (uint32_t)na);
    GT_Check(t, p != NULL, "montaje del paquete A");
    for (uint32_t i = 0; i < GPK_Count(p); i++) {
        const uint8_t* d = (const uint8_t*)GPK_Data(p, i);
        GT_Check(t, ((uintptr_t)(d - big)) % 16 == 0, "cada archivo alineado");
    }

    GPK_Unmount(p);
    GPKB_Free(a);
    GPKB_Free(b);
    remove("/tmp/gpk_a.gpk");
    remove("/tmp/gpk_b.gpk");
}

static void test_defensiva(GTTester* t)
{
    GPKBuilder* b = GPKB_New();
    GT_CheckEqI64(t, GPKB_Add(b, "", "x", 1), -1, "nombre vacío: -1");
    GT_CheckEqI64(t, GPKB_Add(b, NULL, "x", 1), -1, "nombre NULL: -1");
    GT_CheckEqI64(t, GPKB_Add(b, "con/barra", "x", 1), -1, "con '/': -1");
    char long_name[300];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    GT_CheckEqI64(t, GPKB_Add(b, long_name, "x", 1), -1, "nombre > 255: -1");
    GT_CheckEqI64(t, GPKB_Add(b, "dup", "x", 1), 0, "primer dup ok");
    GT_CheckEqI64(t, GPKB_Add(b, "dup", "y", 1), -3, "duplicado: -3");
    GT_CheckEqI64(t, GPKB_Add(b, "ok", "x", 1), 0, "tras dup sigue ok");
    GPKB_Free(b);

    /* montaje: NULL, corto, magic mal, versión mal, truncado               */
    GT_Check(t, GPK_Mount(NULL, 100) == NULL, "mount NULL: NULL");
    GT_Check(t, GPK_Mount(big, 8) == NULL, "mount corto: NULL");
    memcpy(big, "XXXX", 4);
    GT_Check(t, GPK_Mount(big, 64) == NULL, "magic mal: NULL");
    memcpy(big, "GPK1", 4);
    big[4] = 9; /* versión rara                                            */
    GT_Check(t, GPK_Mount(big, 64) == NULL, "versión rara: NULL");
    big[4] = 1;
    GT_Check(t, GPK_Mount(big, 16) == NULL, "sin tabla: NULL");

    GPKPack* p = GPK_Mount(big, 0);
    GT_Check(t, p == NULL, "size 0: NULL");
    GPK_Unmount(NULL); /* no revienta                                       */
    GT_CheckEqU64(t, GPK_Count(NULL), 0, "Count NULL: 0");
    GT_Check(t, GPK_Name(NULL, 0) == NULL, "Name NULL: NULL");
    GT_CheckEqI64(t, GPK_Find(NULL, "x"), -1, "Find NULL: -1");
    GT_CheckEqI64(t, GPKB_Write(NULL, NULL), -1, "Write NULL: -1");
    GT_CheckEqU64(t, GPKB_TotalSize(NULL), 0, "TotalSize NULL: 0");

    /* paquete truncado a mitad del blob: mount ok, dato fuera => NULL      */
    GPKBuilder* tb = GPKB_New();
    uint8_t chunk[100];
    memset(chunk, 7, sizeof(chunk));
    GT_CheckEqI64(t, GPKB_Add(tb, "a.bin", chunk, sizeof(chunk)), 0, "add truncado");
    FILE* f = fopen("/tmp/gpk_t.gpk", "wb");
    GPKB_Write(tb, f);
    fclose(f);
    FILE* g = fopen("/tmp/gpk_t.gpk", "rb");
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);
    p = GPK_Mount(big, (uint32_t)(n - 50)); /* blob cortado                 */
    GT_Check(t, p != NULL, "paquete truncado monta");
    GT_Check(t, GPK_Data(p, 0) == NULL, "dato fuera del buffer: NULL, no crash");
    GPK_Unmount(p);
    GPKB_Free(tb);
    remove("/tmp/gpk_t.gpk");
}

typedef struct Foto {
    uint32_t total, count, sz0, sz1;
    char n0[16], n1[16];
} Foto;

static void test_determinism_memcmp(GTTester* t)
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

    GT_CheckBytes(t, &fa, &fb, sizeof(Foto), "gemelos: foto bit a bit");
    remove("/tmp/gpk_c.gpk");
    remove("/tmp/gpk_d.gpk");
}

static void test_integridad_v2(GTTester* t)
{
    /* GPK2 guarda FNV-1a por entrada y Verify recalcula */
    GPKBuilder* b = builder_muestra();
    FILE* f = fopen("/tmp/gpk_v2.gpk", "wb");
    GT_Check(t, f != NULL, "abrir v2");
    GT_CheckEqI64(t, GPKB_Write(b, f), 0, "escribir v2");
    fclose(f);
    FILE* g = fopen("/tmp/gpk_v2.gpk", "rb");
    GT_Check(t, g != NULL, "releer v2");
    size_t n = fread(big, 1, sizeof(big), g);
    fclose(g);

    GPKPack* p = GPK_Mount(big, (uint32_t)n);
    GT_Check(t, p != NULL, "montar v2");
    GT_CheckEqU64(t, GPK_Version(p), 2, "versión 2");
    GT_CheckEqI64(t, GPK_Verify(p), 0, "íntegro recién escrito");

    int32_t i = GPK_Find(p, "datos.txt");
    const void* d = GPK_Data(p, (uint32_t)i);
    GT_CheckEqU64(t, GPK_Checksum(p, (uint32_t)i),
                  GPK_Fnv1a(d, GPK_Size(p, (uint32_t)i)),
                  "checksum almacenado == recalculado");

    /* corrupción de un byte de datos: Verify señala la entrada */
    int32_t j = GPK_Find(p, "binario.dat");
    const uint8_t* dj = (const uint8_t*)GPK_Data(p, (uint32_t)j);
    GT_Check(t, dj != NULL && dj >= big && dj < big + sizeof big,
             "puntero del binario dentro del buffer");
    big[dj - big + 2] ^= 0xFF;
    GT_CheckEqI64(t, GPK_Verify(p), (int64_t)(j + 1), "corrupción señalada");
    big[dj - big + 2] ^= 0xFF;               /* restaura datos            */
    GT_CheckEqI64(t, GPK_Verify(p), 0, "restaurado: íntegro");

    /* FNV-1a de referencia: "a" = 0xE40C292C, vacío = basis 2166136261 */
    GT_CheckEqU64(t, GPK_Fnv1a("a", 1), 0xE40C292Cu, "FNV de \"a\"");
    GT_CheckEqU64(t, GPK_Fnv1a("", 0), 2166136261u, "FNV vacío = basis");
    GT_CheckEqU64(t, GPK_Fnv1a(NULL, 0), 2166136261u, "FNV NULL = basis");

    /* GPK1 retrocompatible: entrada v1 sin campo fnv se sigue montando */
    static const uint8_t v1hdr[16] = { 0x47, 0x50, 0x4B, 0x31,  /* "GPK1" */
        0x01, 0x00, 0x00, 0x00,  /* version 1 */
        0x00, 0x00, 0x00, 0x00,  /* count 0   */
        0x10, 0x00, 0x00, 0x00 } /* dataOff 16 */;
    GPKPack* p1 = GPK_Mount(v1hdr, sizeof v1hdr);
    GT_Check(t, p1 != NULL, "GPK1 retrocompatible monta");
    GT_CheckEqU64(t, GPK_Version(p1), 1, "versión 1");
    GT_CheckEqU64(t, GPK_Count(p1), 0, "sin entradas");
    GT_CheckEqI64(t, GPK_Verify(p1), 0, "GPK1: verify 0");
    GT_CheckEqU64(t, GPK_Checksum(p1, 0), 0, "GPK1: checksum 0");
    GPK_Unmount(p1);

    /* versión desconocida: rechazada */
    uint8_t v9[16];
    memcpy(v9, v1hdr, 16);
    v9[4] = 9;
    GT_Check(t, GPK_Mount(v9, sizeof v9) == NULL, "versión 9: NULL");

    GT_CheckEqI64(t, GPK_Verify(NULL), -1, "Verify NULL: -1");
    GT_CheckEqU64(t, GPK_Version(NULL), 0, "Version NULL: 0");

    GPK_Unmount(p);
    GPKB_Free(b);
    remove("/tmp/gpk_v2.gpk");
}

/* --------------------------------------- búsqueda por prefijo (v0.3) --- */

static void test_find_prefix(GTTester* t)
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
    GT_Check(t, f != NULL, "abrir prefijo");
    GT_CheckEqI64(t, GPKB_Write(b, f), 0, "escribir prefijo");
    fclose(f);
    GPKB_Free(b);
    f = fopen("/tmp/gpk_prefijo.gpk", "rb");
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, (uint32_t)n);
    GT_Check(t, p != NULL, "montar prefijo");

    /* prefijo "assets_": primera es assets_img_a.png, rango de 3         */
    int32_t i0 = GPK_FindPrefix(p, "assets_", 7);
    GT_CheckEqI64(t, i0, 1, "assets.png (punto < raya) va antes");
    char nm[64];
    name_of(p, (uint32_t)i0, nm, sizeof(nm));
    GT_Check(t, strcmp(nm, "assets_img_a.png") == 0, "primera con prefijo");
    int32_t rango = 0;
    for (uint32_t i = (uint32_t)i0; i < GPK_Count(p); i++) {
        name_of(p, i, nm, sizeof(nm));
        if (strncmp(nm, "assets_", 7) != 0)
            break;
        rango++;
    }
    GT_CheckEqI64(t, rango, 3, "rango de 3 (assets.png NO lleva _)");

    /* prefijo "assets" (sin raya): rango de 4                            */
    int32_t j0 = GPK_FindPrefix(p, "assets", 6);
    name_of(p, (uint32_t)j0, nm, sizeof(nm));
    GT_Check(t, strcmp(nm, "assets.png") == 0, "primera con assets");
    rango = 0;
    for (uint32_t i = (uint32_t)j0; i < GPK_Count(p); i++) {
        name_of(p, i, nm, sizeof(nm));
        if (strncmp(nm, "assets", 6) != 0)
            break;
        rango++;
    }
    GT_CheckEqI64(t, rango, 4, "rango de 4");

    /* prefijo vacío = primera entrada; prefijo sin match = -1            */
    GT_CheckEqI64(t, GPK_FindPrefix(p, "", 0), 0, "prefijo vacío: 0");
    GT_CheckEqI64(t, GPK_FindPrefix(p, "zzz", 3), -1, "sin match: -1");
    GT_CheckEqI64(t, GPK_FindPrefix(p, "img_sola.pngX", 13), -1,
                  "prefijo más largo que el nombre: -1");
    GT_CheckEqI64(t, GPK_FindPrefix(NULL, "a", 1), -1, "NULL: -1");

    GPK_Unmount(p);
    remove("/tmp/gpk_prefijo.gpk");
}

int main(void)
{
    GTTester* t = GT_New("gpack oracle");

    test_builder_and_lectura(t);
    test_golden_package(t);
    test_determinism_and_alineacion(t);
    test_defensiva(t);
    test_determinism_memcmp(t);
    test_integridad_v2(t);
    test_find_prefix(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}

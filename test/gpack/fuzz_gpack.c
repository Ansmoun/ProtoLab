/* fuzz_gpack.c — fuzz determinista (gtest) de gpack: 12k operaciones LCG
 * sobre UN builder real (adds válidos, inválidos, duplicados) con las
 * invariantes del diseño (docs/DISENO.md) verificadas: tabla estrictamente
 * creciente por nombre, Find binario consistente por NOMBRE (la tabla se
 * ordena: el índice de inserción no es la posición), checksum almacenado
 * == FNV-1a recalculado, FindPrefix rango correcto, TotalSize == tamaño
 * escrito, contadores aceptados = presentes + dups. Verificación íntegra
 * rebuild+mount+verify cada 8 ops. Golden byte a byte del estado final +
 * presupuesto mount+find+verify con límite duro. Sale 0 solo si TODO pasó. */
#include "gpack.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

#define NOM_MAX 72 /* nombres f000..f071: algunos caen fuera y son nuevos  */

typedef struct {
    GPKBuilder* b;
    uint32_t aceptados, rechazados, dup, fuera;
    uint32_t mounts, verifies_ok;
    uint64_t bytes_servidos;
    /* registro POR NOMBRE (la tabla se ordena al escribir) */
    uint8_t presente[NOM_MAX];
    uint32_t sizes[NOM_MAX];
    uint32_t fnvs[NOM_MAX];
} Ctx;

/* contenido determinista de una entrada: bytes derivados de su semilla */
static void contenido(uint8_t* buf, uint32_t n, uint32_t seed)
{
    uint32_t s = seed;
    for (uint32_t i = 0; i < n; i++) {
        s = s * 1664525u + 1013904223u;
        buf[i] = (uint8_t)(s >> 24);
    }
}

/* monta el paquete actual y verifica TODAS las invariantes; 0 = ok */
static int verifica_paquete(Ctx* c)
{
    char ruta[] = "/tmp/gpk_fuzz.gpk";
    FILE* f = fopen(ruta, "wb");
    if (!f)
        return 1;
    if (GPKB_Write(c->b, f) != 0) {
        fclose(f);
        return 2;
    }
    fclose(f);
    f = fopen(ruta, "rb");
    static uint8_t buf[1 << 20];
    uint32_t n = (uint32_t)fread(buf, 1, sizeof(buf), f);
    fclose(f);
    if (n != GPKB_TotalSize(c->b))
        return 3; /* escrito != presupuestado */

    GPKPack* p = GPK_Mount(buf, n);
    if (!p)
        return 4;
    c->mounts++;

    /* invariante 1: count == rastreadas + nuevas fuera de registro */
    uint32_t presentes = 0;
    for (int k = 0; k < NOM_MAX; k++)
        presentes += c->presente[k];
    if (GPK_Count(p) != presentes + c->fuera)
        return 5;

    /* invariante 2: tabla estrictamente creciente por nombre */
    for (uint32_t i = 1; i < GPK_Count(p); i++) {
        uint32_t l0 = GPK_NameLen(p, i - 1), l1 = GPK_NameLen(p, i);
        int m = memcmp(GPK_Name(p, i - 1), GPK_Name(p, i),
                       l0 < l1 ? l0 : l1);
        if (m > 0 || (m == 0 && l0 >= l1))
            return 6;
    }

    /* invariante 3: por NOMBRE, find/size/data/checksum exactos */
    char nm[8];
    for (int k = 0; k < NOM_MAX; k++) {
        if (!c->presente[k])
            continue;
        snprintf(nm, sizeof(nm), "f%03d", k);
        int32_t idx = GPK_Find(p, nm);
        if (idx < 0)
            return 7;
        if (GPK_Size(p, (uint32_t)idx) != c->sizes[k])
            return 8;
        if (GPK_Fnv1a(GPK_Data(p, (uint32_t)idx), c->sizes[k]) != c->fnvs[k])
            return 9;
        if (GPK_Checksum(p, (uint32_t)idx) != c->fnvs[k])
            return 10;
    }
    if (GPK_Verify(p) != 0)
        return 11;
    c->verifies_ok++;

    /* invariante 4: FindPrefix("f0") devuelve la PRIMERA entrada cuyo
     * nombre empieza por "f0" (f000..f009; f010+ no) */
    int32_t i0 = GPK_FindPrefix(p, "f0", 2);
    int primero = -1;
    for (int k = 0; k < NOM_MAX; k++) {
        if (!c->presente[k])
            continue;
        snprintf(nm, sizeof(nm), "f%03d", k);
        if (memcmp(nm, "f0", 2) == 0) {
            primero = k;
            break;
        }
    }
    if (primero >= 0) {
        if (i0 < 0)
            return 12;
        snprintf(nm, sizeof(nm), "f%03d", primero);
        if (GPK_NameLen(p, (uint32_t)i0) != 4
            || memcmp(GPK_Name(p, (uint32_t)i0), nm, 4) != 0)
            return 13;
    }

    GPK_Unmount(p);
    remove(ruta);
    return 0;
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    Ctx* c = (Ctx*)ud;
    (void)caso;

    uint32_t op = a % 10;
    if (op < 7) { /* add de entrada */
        char nm[8];
        uint32_t k = b % (NOM_MAX + 8); /* a veces fuera de rango: si ya
                                         * existe es duplicado, si no, nuevo */
        snprintf(nm, sizeof(nm), "f%03u", k);
        uint32_t size = (b >> 8) % 96; /* 0..95 bytes, a veces 0 */
        uint8_t datos[96];
        contenido(datos, size, b | (a << 16));
        int rc = GPKB_Add(c->b, nm, size ? datos : NULL, size);
        if (rc == 0) {
            c->aceptados++;
            c->bytes_servidos += size;
            if (k >= NOM_MAX)
                c->fuera++; /* nombre nuevo no rastreado (f072..f079) */
            else if (!c->presente[k]) {
                c->presente[k] = 1;
                c->sizes[k] = size;
                c->fnvs[k] = GPK_Fnv1a(datos, size);
            }
        } else if (rc == -3) {
            c->dup++;
        } else {
            c->rechazados++;
        }
    } else if (op == 7) { /* add inválido: nunca entra, nunca corrompe */
        int rc = (b & 1) ? GPKB_Add(c->b, "con/barra", "x", 1)
                         : GPKB_Add(c->b, "", "x", 1);
        if (rc == 0)
            return 20; /* un inválido jamás se acepta */
        c->rechazados++;
    } else { /* verificación íntegra del paquete actual */
        int rc = verifica_paquete(c);
        if (rc != 0)
            return 30 + (uint32_t)rc;
    }

    /* invariante global: cada add aceptado creó UNA entrada nueva
     * (rastreada o fuera de registro); dup/rechazados no la cambian */
    uint32_t presentes = 0;
    for (int k = 0; k < NOM_MAX; k++)
        presentes += c->presente[k];
    if (c->aceptados != presentes + c->fuera)
        return 40;
    return 0;
}

int main(void)
{
    GTTester* t = GT_New("gpack fuzz");
    Ctx c;
    memset(&c, 0, sizeof(c));
    c.b = GPKB_New();

    /* F1: fuzz 12k ops con invariantes (cada 8 ops: rebuild+mount+verify) */
    GT_Fuzz(t, "gpack", 0x51E15u, 12000u, fuzz_op, &c);

    /* F2: golden byte a byte del estado final de contadores */
    {
        struct {
            uint32_t aceptados, rechazados, dup, fuera;
            uint32_t presentes, mounts, verifies_ok;
            uint64_t bytes_servidos;
        } est;
        memset(&est, 0, sizeof(est));
        est.aceptados = c.aceptados;
        est.rechazados = c.rechazados;
        est.dup = c.dup;
        est.fuera = c.fuera;
        for (int k = 0; k < NOM_MAX; k++)
            est.presentes += c.presente[k];
        est.mounts = c.mounts;
        est.verifies_ok = c.verifies_ok;
        est.bytes_servidos = c.bytes_servidos;
        GT_Golden(t, "../../test/gpack/golden/fuzz_estado_v1.bin", &est, sizeof(est));
    }

    /* F3: presupuesto mount+find+verify con 512 entradas reales */
    {
        GPKBuilder* b = GPKB_New();
        uint8_t datos[64];
        memset(datos, 5, sizeof(datos));
        char nm[16];
        for (int i = 0; i < 512; i++) {
            snprintf(nm, sizeof(nm), "entrada_%04d", i);
            GPKB_Add(b, nm, datos, sizeof(datos));
        }
        static uint8_t buf[1 << 20];
        char ruta[] = "/tmp/gpk_bench.gpk";
        FILE* f = fopen(ruta, "wb");
        GPKB_Write(b, f);
        fclose(f);
        f = fopen(ruta, "rb");
        uint32_t n = (uint32_t)fread(buf, 1, sizeof(buf), f);
        fclose(f);

        double t0 = GT_NowMs();
        uint32_t usos = 0;
        for (int i = 0; i < 1000; i++) {
            GPKPack* p = GPK_Mount(buf, n);
            usos += GPK_Find(p, "entrada_0511") >= 0; /* binaria: no está */
            GPK_Unmount(p);
        }
        double caliente = (GT_NowMs() - t0) / 1000.0;
        GT_Budget(t, "mount+find 512 entradas (camino caliente)", caliente,
                  0.05);
        t0 = GT_NowMs();
        for (int i = 0; i < 1000; i++) {
            GPKPack* p = GPK_Mount(buf, n);
            usos += GPK_Verify(p) == 0;
            GPK_Unmount(p);
        }
        double carga = (GT_NowMs() - t0) / 1000.0;
        GT_Budget(t, "mount+verify 512 entradas (carga)", carga, 0.20);
        printf("presupuesto: caliente mount+find %.4f ms (<= 0.05) · carga "
               "mount+verify %.4f ms (<= 0.20) · 512 entradas, usos %u\n",
               caliente, carga, usos);
        GPKB_Free(b);
        remove(ruta);
    }

    GPKB_Free(c.b);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}

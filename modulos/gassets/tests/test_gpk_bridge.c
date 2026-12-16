#define _POSIX_C_SOURCE 200809L
/* gassets — oráculo del puente GPK (B17): fuentes con prioridad de parche */
#include "gassets_gpk.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

typedef struct { int log[64]; int n; } DrainLog;
static void r_log(int id, uint32_t ver, void *u)
{
    DrainLog *l = (DrainLog *)u;
    l->log[l->n++] = id * 1000 + (int)(ver % 1000);
}

/* construye un GPK1 en memoria con las entradas dadas */
static GPKPack *build_pack(const char **names, const char **datas,
                           const uint32_t *sizes, int n,
                           uint8_t *buf, uint32_t cap, uint32_t *packSize)
{
    GPKBuilder *b = GPKB_New();
    if (!b) return NULL;
    for (int i = 0; i < n; i++)
        if (GPKB_Add(b, names[i], datas[i], sizes[i]) != 0) {
            GPKB_Free(b); return NULL;
        }
    *packSize = GPKB_TotalSize(b);
    if (*packSize > cap) { GPKB_Free(b); return NULL; }
    FILE *f = fmemopen(buf, cap, "wb");
    if (!f || GPKB_Write(b, f) != 0) { fclose(f); GPKB_Free(b); return NULL; }
    fclose(f);
    GPKB_Free(b);
    return GPK_Mount(buf, *packSize);
}

int main(void)
{
#if !defined(__APPLE__)
    printf("== gassets+gpack puente ==\n");

    uint8_t bufBase[4096], bufMod[4096];
    uint32_t baseSize = 0, modSize = 0;
    const char *nBase[] = { "atlas.pak", "tex_hero.png", "sonido.wav" };
    const char *dBase[] = { "ATLAS-BASE", "HERO-BASE", "WAV-BASE" };
    const uint32_t sBase[] = { 10, 9, 8 };
    const char *nMod[] = { "atlas.pak" };
    const char *dMod[] = { "ATLAS-DEL-MOD" };
    const uint32_t sMod[] = { 13 };

    GPKPack *base = build_pack(nBase, dBase, sBase, 3, bufBase, sizeof bufBase, &baseSize);
    GPKPack *mod  = build_pack(nMod, dMod, sMod, 1, bufMod, sizeof bufMod, &modSize);
    CHECK(base && mod, "dos paquetes GPK1 construidos y montados");
    if (!base || !mod) return 1;

    GAConfig cfg = { 0, 0 };
    CHECK(GA_Init(&cfg) == 0, "gassets init");
    int atlas = GA_Id("atlas.pak");
    int tex   = GA_Id("tex_hero.png");
    int wav   = GA_Id("sonido.wav");
    CHECK(GA_Depend(tex, atlas) == GA_OK, "tex depende de atlas");

    /* 1. sin fuentes: import = NOT_FOUND */
    CHECK(GA_GPK_SourceCount() == 0, "cero fuentes");
    CHECK(GA_GPK_Import(atlas) == GA_ERR_NOT_FOUND, "import sin fuentes");

    /* 2. montar base y mod (último gana) */
    CHECK(GA_GPK_RegisterSource(base) == 0, "fuente base");
    CHECK(GA_GPK_RegisterSource(mod) == 0, "fuente mod (parche)");
    CHECK(GA_GPK_SourceCount() == 2, "dos fuentes");
    CHECK(GA_GPK_WhereIs(atlas) == 1, "atlas resuelto en el MOD (última)");
    CHECK(GA_GPK_WhereIs(tex) == 0, "tex solo está en la base");

    /* 3. import desde el mod: publica v1 con los bytes del parche */
    CHECK(GA_GPK_Import(atlas) == GA_OK, "import atlas");
    uint32_t sz = 0;
    const char *ab = (const char *)GA_Bytes(atlas, &sz);
    CHECK(sz == 13 && memcmp(ab, "ATLAS-DEL-MOD", 13) == 0,
          "bytes del MOD (parche pisa base)");
    CHECK(GA_Version(atlas) == 1, "versión 1 tras import");
    CHECK(GA_IsDirty(atlas) == 1, "sucio tras import");

    /* 4. import de la base después del parche: el parche SIGUE ganando */
    CHECK(GA_GPK_Import(tex) == GA_OK, "import tex");
    CHECK(GA_Version(tex) == 1, "tex v1");
    CHECK(GA_IsDirty(tex) == 1, "tex sucia (también por dependencia del atlas)");

    /* 5. drain en orden de id con versiones propias */
    DrainLog l = { { 0 }, 0 };
    GA_DrainReloads(r_log, &l);
    CHECK(l.n == 2 && l.log[0] == atlas * 1000 + 1 && l.log[1] == tex * 1000 + 1,
          "drain: atlas y tex en orden, v1");
    CHECK(GA_GPK_Import(wav) == GA_OK, "import wav (base)");
    uint32_t wsz = 0;
    CHECK(memcmp(GA_Bytes(wav, &wsz), "WAV-BASE", 8) == 0 && wsz == 8,
          "bytes de la base sin mod");

    /* 6. errores */
    CHECK(GA_GPK_RegisterSource(NULL) == -2, "pack nulo");
    CHECK(GA_GPK_Import(-5) == GA_ERR_ARG, "import id malo");
    CHECK(GA_GPK_WhereIs(-5) == -1, "whereIs id malo");
    int fantasma = GA_Id("no_esta_en_ningun_pak");
    CHECK(GA_GPK_Import(fantasma) == GA_ERR_NOT_FOUND, "nombre ausente en fuentes");

    /* 7. determinismo: dos cadenas gemelas memcmp */
    {
        static char ca[2048], cb[2048];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        GA_Shutdown();                       /* lección: Init hereda si no se apaga */
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            uint8_t bb[4096], mm[4096];
            uint32_t bs = 0, ms = 0;
            GA_GPK_ResetSources();           /* nueva sesión, fuentes vacías */
            GPKPack *pb = build_pack(nBase, dBase, sBase, 3, bb, sizeof bb, &bs);
            GPKPack *pm = build_pack(nMod, dMod, sMod, 1, mm, sizeof mm, &ms);
            GAConfig c2 = { 0, 0 };
            GA_Init(&c2);
            int a = GA_Id("atlas.pak"), t = GA_Id("tex_hero.png");
            GA_Depend(t, a);
            GA_GPK_RegisterSource(pb);
            GA_GPK_RegisterSource(pm);
            GA_GPK_Import(a);
            GA_GPK_Import(t);
            GA_Publish(a, "REBUILD", 7);     /* reconstrucción tras recarga */
            DrainLog ld = { { 0 }, 0 };
            GA_DrainReloads(r_log, &ld);
            for (int k = 0; k < ld.n; k++)
                off += (size_t)snprintf(dst + off, 32, "%d\n", ld.log[k]);
            uint32_t s2z = 0;
            const char *ax = (const char *)GA_Bytes(a, &s2z);
            off += (size_t)snprintf(dst + off, 40, "%u %.*s\n",
                                    GA_Version(a), (int)s2z, ax);
            GPK_Unmount(pb); GPK_Unmount(pm);
            GA_Shutdown();
        }
        CHECK(memcmp(ca, cb, sizeof ca) == 0, "mundos gemelos idénticos (memcmp)");
    }

    GPK_Unmount(base); GPK_Unmount(mod);
    GA_Shutdown();
    printf("== %d/%d checks %s ==\n", g_checks - g_fail, g_checks,
           g_fail ? "FALLOS" : "ok");
    return g_fail ? 1 : 0;
#else
    (void)build_pack;
    return 0;
#endif
}

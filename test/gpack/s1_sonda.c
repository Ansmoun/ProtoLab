/* s1_sonda.c — criterio S1 del MANIFIESTO-PARIDAD: assets compilados
 * empaquetados (.gpk) que el runtime lee POR ID (búsqueda binaria por
 * nombre plano) y un paquete CORRUPTO es DETECTABLE (FNV-1a por
 * entrada). Solo API pública de gpack. Determinista. */
#include "../../modulos/gpack/src/gpack.h"

#include <stdio.h>
#include <string.h>


static void fill(uint8_t* b, uint32_t n, uint32_t seed)
{
    uint32_t h = seed;
    for (uint32_t i = 0; i < n; i++) {
        h = (h ^ 0x41) * 16777619u;
        b[i] = (uint8_t)(h >> 24);
    }
}

static GPKPack* montar(const void* buf, uint32_t n)
{
    static uint8_t copia[8192];
    memcpy(copia, buf, n);
    return GPK_Mount(copia, n);
}

int main(void)
{
    int fails = 0;

    /* build: empaqueta 3 assets */
    GPKBuilder* b = GPKB_New();
    uint8_t tex[256], snd[77], lvl[1024];
    fill(tex, sizeof(tex), 0x11111111u);
    fill(snd, sizeof(snd), 0x22222222u);
    fill(lvl, sizeof(lvl), 0x33333333u);
    if (GPKB_Add(b, "assets_tex_hero.rla", tex, sizeof(tex)) != 0 ||
        GPKB_Add(b, "assets_snd_shot.rla", snd, sizeof(snd)) != 0 ||
        GPKB_Add(b, "maps_lvl01.rla", lvl, sizeof(lvl)) != 0) {
        printf("FALLO add\n");
        return 2;
    }
    FILE* f = fopen("/tmp/s1_sonda.gpk", "wb");
    if (!f || GPKB_Write(b, f) != 0) {
        printf("FALLO write\n");
        return 2;
    }
    fclose(f);
    uint32_t total = GPKB_TotalSize(b);
    GPKB_Free(b);
    printf("build: paquete de %u bytes, 3 entradas\n", (unsigned)total);

    /* runtime: leer POR ID */
    static uint8_t buf[8192];
    f = fopen("/tmp/s1_sonda.gpk", "rb");
    uint32_t n = (uint32_t)fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, n);
    if (!p || GPK_Count(p) != 3 || GPK_Verify(p) != 0) {
        printf("FALLO montaje/verify\n");
        return 2;
    }
    int32_t id_tex = GPK_Find(p, "assets_tex_hero.rla");
    int32_t id_lvl = GPK_Find(p, "maps_lvl01.rla");
    int32_t id_inexistente = GPK_Find(p, "no_existe.rla");
    printf("ids: tex=%d lvl=%d inexistente=%d\n", (int)id_tex, (int)id_lvl,
           (int)id_inexistente);
    if (id_tex < 0 || id_lvl < 0 || id_inexistente != -1) {
        printf("FALLO busqueda por id\n");
        fails++;
    }
    if (memcmp(GPK_Data(p, (uint32_t)id_tex), tex, sizeof(tex)) != 0 ||
        GPK_Size(p, (uint32_t)id_tex) != sizeof(tex)) {
        printf("FALLO lectura por id\n");
        fails++;
    }

    /* corrupto detectable: voltear 1 byte del blob de la entrada 1 */
    uint32_t off = 0;
    uint8_t* mut = (uint8_t*)buf;
    /* localizar el offset del dato de la entrada 1 dentro del archivo */
    /* busco el primer byte de snd dentro del buffer tras la tabla */
    uint8_t* hit = NULL;
    for (uint32_t i = 0; i + sizeof(snd) <= n; i++) {
        if (memcmp(mut + i, snd, sizeof(snd)) == 0) {
            hit = mut + i;
            off = i;
            break;
        }
    }
    if (!hit) {
        printf("FALLO localizar blob\n");
        return 2;
    }
    hit[0] ^= 0xFF;
    printf("corrupcion: 1 byte volteado en offset %u\n", (unsigned)off);
    GPKPack* pc = montar(buf, n);
    if (!pc) {
        printf("FALLO montar corrupto (tambien valida deteccion)\n");
        fails++;
    } else {
        int v = GPK_Verify(pc);
        printf("GPK_Verify del corrupto: %d (0=integro, n>0=entrada corrupta)\n",
               v);
        if (v <= 0) {
            printf("FALLO: corrupcion NO detectada\n");
            fails++;
        }
        /* la entrada NO tocada sigue leyéndose bien */
        int32_t id2 = GPK_Find(pc, "maps_lvl01.rla");
        if (id2 < 0 ||
            memcmp(GPK_Data(pc, (uint32_t)id2), lvl, sizeof(lvl)) != 0) {
            printf("FALLO: entrada sana alterada\n");
            fails++;
        }
        GPK_Unmount(pc);
    }

    GPK_Unmount(p);
    printf("s1: %s (%d fallos)\n",
           fails ? "FALLOS" : "empaquetado + lectura por id + corrupcion detectable OK",
           fails);
    return fails ? 1 : 0;
}

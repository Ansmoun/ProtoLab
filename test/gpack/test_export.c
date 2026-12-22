/* test_export.c — test de carga de gexport (S5, BACKLOG M2-3): el paquete
 * jugable se CARGA. End-to-end sobre pack_tool real (system()): fixture
 * determinista de juego -> export -> montaje GPK2 -> verificación por
 * entrada (tamaño, bytes, checksum FNV-1a) -> arranque (config por
 * nombre, assets por prefijo). Determinismo: dos exports -> paquete y
 * manifiesto idénticos byte a byte.
 * Uso: test_export <ruta_pack_tool> [dir_fixture]                      */
#include "../../modules/gpack/src/gpack.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>

static int checks, fails;
#define CHECK(cond) \
    do { \
        checks++; \
        if (!(cond)) { \
            fails++; \
            printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond); \
        } \
    } while (0)

/* contenido determinista: FNV-1a como PRNG (sin rand, sin reloj) */
static uint32_t fnv_step(uint32_t h, uint8_t b)
{
    return (h ^ b) * 16777619u;
}

static void fill_fnv(uint8_t* buf, uint32_t n, uint32_t seed)
{
    uint32_t h = seed;
    for (uint32_t i = 0; i < n; i++) {
        h = fnv_step(h, 0x41 + (uint8_t)(i & 0xFF));
        buf[i] = (uint8_t)(h >> 24);
    }
}

static void write_file(const char* path, const void* data, uint32_t n)
{
    FILE* f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "no puedo escribir %s\n", path);
        exit(2);
    }
    fwrite(data, 1, n, f);
    fclose(f);
}

static uint32_t read_file(const char* path, uint8_t* buf, uint32_t cap)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return 0;
    uint32_t n = (uint32_t)fread(buf, 1, cap, f);
    fclose(f);
    return n;
}

static char FIX[256];
static char PK1[512], PK2[512], MF1[512], MF2[512];
static char P_CFG[512], P_TEX[512], P_BOOM[512], P_SHOT[512], P_JUEGO[512], P_BIN1[512];

static void build_paths(void)
{
    snprintf(P_CFG, sizeof(P_CFG), "%s/config.toml", FIX);
    snprintf(P_TEX, sizeof(P_TEX), "%s/assets/tex_hero.rla", FIX);
    snprintf(P_BOOM, sizeof(P_BOOM), "%s/assets/snd/boom.rla", FIX);
    snprintf(P_SHOT, sizeof(P_SHOT), "%s/assets/snd/shot.rla", FIX);
    snprintf(P_JUEGO, sizeof(P_JUEGO), "%s/juego.bin", FIX);
    snprintf(P_BIN1, sizeof(P_BIN1), "%s_1.bin", FIX);
}

static void build_fixture(void)
{
    static uint8_t bin[1024], tex[333], shot[77], boom[211], juego[4096];
    char sub[512];

    snprintf(sub, sizeof(sub), "rm -rf %s", FIX);
    if (system(sub) != 0) {
    }
    snprintf(sub, sizeof(sub), "mkdir -p %s/assets/snd", FIX);
    if (system(sub) != 0) {
    }

    fill_fnv(bin, sizeof(bin), 2166136261u);
    fill_fnv(tex, sizeof(tex), 0x12345678u);
    fill_fnv(shot, sizeof(shot), 0xDEADBEEFu);
    fill_fnv(boom, sizeof(boom), 0x00C0FFEEu);
    fill_fnv(juego, sizeof(juego), 0x0BADF00Du);

    static const char CFG[] = "[juego]\nnombre = \"pong\"\n";
    build_paths();
    write_file(P_CFG, CFG, (uint32_t)(sizeof(CFG) - 1));
    write_file(P_TEX, tex, sizeof(tex));
    write_file(P_SHOT, shot, sizeof(shot));
    write_file(P_BOOM, boom, sizeof(boom));
    write_file(P_JUEGO, juego, sizeof(juego));
}

/* devuelve 1 si dos archivos son idénticos byte a byte */
static int same_file(const char* a, const char* b)
{
    static uint8_t ba[64 * 1024 * 1024], bb[64 * 1024 * 1024];
    uint32_t na = read_file(a, ba, sizeof(ba));
    uint32_t nb = read_file(b, bb, sizeof(bb));
    return na == nb && memcmp(ba, bb, na) == 0;
}

/* verifica una entrada del paquete montado contra su original en disco */
static void check_entry(GPKPack* p, const char* flat, const char* diskpath,
                        uint32_t fnv_golden)
{
    static uint8_t orig[4 * 1024 * 1024];
    uint32_t n = read_file(diskpath, orig, sizeof(orig));
    CHECK(n > 0);

    int32_t idx = GPK_Find(p, flat);
    CHECK(idx >= 0);
    if (idx < 0)
        return;
    CHECK(GPK_Size(p, (uint32_t)idx) == n);
    CHECK(GPK_NameLen(p, (uint32_t)idx) == strlen(flat));
    CHECK(memcmp(GPK_Name(p, (uint32_t)idx), flat, strlen(flat)) == 0);
    CHECK(memcmp(GPK_Data(p, (uint32_t)idx), orig, n) == 0);
    CHECK(GPK_Checksum(p, (uint32_t)idx) == GPK_Fnv1a(orig, n));
    CHECK(GPK_Checksum(p, (uint32_t)idx) == fnv_golden);

    printf("  entrada %-22s size=%-5u fnv=%08x\n", flat, n,
           (unsigned)GPK_Checksum(p, (uint32_t)idx));
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        fprintf(stderr, "uso: test_export <ruta_pack_tool> [dir_fixture]\n");
        return 2;
    }
    snprintf(FIX, sizeof(FIX), "%s", argc > 2 ? argv[2] : "/tmp/gexport_fixture");
    snprintf(PK1, sizeof(PK1), "%s_1.gpk", FIX);
    snprintf(PK2, sizeof(PK2), "%s_2.gpk", FIX);
    snprintf(MF1, sizeof(MF1), "%s_1.manifiesto.txt", FIX);
    snprintf(MF2, sizeof(MF2), "%s_2.manifiesto.txt", FIX);

    /* ---- fixture determinista del juego ---- */
    build_fixture();

    /* ---- export x2 vía gexport.sh real (empaquetado final) ---- */
    char cmd[1024];
    const char* tool = argv[1];
    const char* script = "tools/gexport.sh";
    snprintf(cmd, sizeof(cmd), "PACK_TOOL=%s sh %s %s %s_1 %s/juego.bin 2>&1",
             tool, script, FIX, FIX, FIX);
    int rc = system(cmd);
    CHECK(WIFEXITED(rc) && WEXITSTATUS(rc) == 0);
    snprintf(cmd, sizeof(cmd), "PACK_TOOL=%s sh %s %s %s_2 2>&1", tool,
             script, FIX, FIX);
    rc = system(cmd);
    CHECK(WIFEXITED(rc) && WEXITSTATUS(rc) == 0);
    CHECK(same_file(PK1, PK2));   /* paquete jugable idéntico ×2 */
    CHECK(same_file(MF1, MF2));   /* manifiesto idéntico ×2      */
    CHECK(same_file(P_JUEGO, P_BIN1)); /* binario copiado */

    /* ---- carga: montar el paquete y verificar íntegro ---- */
    static uint8_t buf[64 * 1024 * 1024];
    uint32_t pksize = read_file(PK1, buf, sizeof(buf));
    CHECK(pksize > 0);
    CHECK(pksize == 4944); /* golden: tamaño exacto del paquete */
    GPKPack* p = GPK_Mount(buf, pksize);
    CHECK(p != NULL);
    if (!p)
        return 1;
    CHECK(GPK_Version(p) == 2);
    CHECK(GPK_Count(p) == 5);
    CHECK(GPK_Verify(p) == 0);
    printf("paquete jugable: %u bytes, GPK%u, %u entradas, íntegro\n",
           (unsigned)pksize, (unsigned)GPK_Version(p),
           (unsigned)GPK_Count(p));

    /* ---- verificación por entrada contra el árbol original ---- */
    /* orden de la tabla = alfabético: assets_* < config.toml < juego.bin */
    check_entry(p, "assets_snd_boom.rla", P_BOOM, 0x2f1165ddu);
    check_entry(p, "assets_snd_shot.rla", P_SHOT, 0x1f3d461cu);
    check_entry(p, "assets_tex_hero.rla", P_TEX, 0xff7f0b1eu);
    check_entry(p, "config.toml", P_CFG, 0xaf9927d5u);
    check_entry(p, "juego.bin", P_JUEGO, 0x235e2437u);

    /* ---- arranque del juego: config por nombre ---- */
    int32_t cfg = GPK_Find(p, "config.toml");
    CHECK(cfg == 3); /* la tabla está ordenada por nombre */
    static const char CFG[] = "[juego]\nnombre = \"pong\"\n";
    CHECK(GPK_Size(p, (uint32_t)cfg) == sizeof(CFG) - 1);
    CHECK(memcmp(GPK_Data(p, (uint32_t)cfg), CFG, sizeof(CFG) - 1) == 0);

    /* ---- arranque: TODOS los assets por prefijo (5->3 con assets_) ---- */
    int32_t first = GPK_FindPrefix(p, "assets_", 7);
    CHECK(first >= 0);
    int32_t n_assets = 0;
    for (int32_t i = first; i < (int32_t)GPK_Count(p); i++) {
        if (memcmp(GPK_Name(p, (uint32_t)i), "assets_", 7) != 0)
            break;
        n_assets++;
    }
    CHECK(n_assets == 3);
    printf("arranque: config.toml + %d assets por prefijo\n", n_assets);

    /* ---- el manifiesto coincide con el paquete ---- */
    static char mf[256 * 1024];
    FILE* f = fopen(MF1, "r");
    CHECK(f != NULL);
    size_t mfn = f ? fread(mf, 1, sizeof(mf) - 1, f) : 0;
    if (f)
        fclose(f);
    mf[mfn] = 0;
    CHECK(strstr(mf, "GPK2 5 entradas 4741 bytes de datos\n") == mf);
    CHECK(strstr(mf, "[3]       24 af9927d5 config.toml") != NULL);
    CHECK(strstr(mf, "config.toml") != NULL);
    CHECK(strstr(mf, "assets_tex_hero.rla") != NULL);
    CHECK(strstr(mf, "juego.bin") != NULL);

    GPK_Unmount(p);
    printf("%d/%d checks en verde\n", checks - fails, checks);
    return fails ? 1 : 0;
}

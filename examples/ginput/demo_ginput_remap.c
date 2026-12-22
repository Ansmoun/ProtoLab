/* demo_ginput_remap.c — MANIFIESTO-PARIDAD A2: entrada unificada con
 * remap, demo de aceptación "remap en vivo persiste".
 *
 * Guion determinista (fuentes simuladas por GI_SetButton, sin raylib):
 *   SESIÓN 1: saltar = tecla 3 (teclado) y botón A (gamepad); tecla 3
 *             salta; frame 20 REMAP EN VIVO a tecla 7 (dentro del bucle);
 *             tecla 7 salta y la 3 queda muerta; perfil → gsave + Commit.
 *   SESIÓN 2: mundo NUEVO, sin ejecutar remap alguno: GSv_Load +
 *             GI_LoadBindings del perfil persistido → la tecla 7 salta
 *             (el remap SOBREVIVIÓ) y la 3 sigue muerta.
 *   GEMELOS:  dos sesiones frescas idénticas sin save → trazas byte a
 *             byte (memcmp). Sale 0 solo si todo se cumple.
 */
#include "ginput.h"
#include "gsave.h"

#include <stdio.h>
#include <string.h>

#define KB 0    /* fuente 0: teclado */
#define PAD 1   /* fuente 1: gamepad */
#define PATH_SAVE "build/a2_remap.bin"

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

typedef struct { char lines[80][48]; int n; } Traza;

static Traza *g_t;
static int    g_jump_id, g_kb;
static int    g_frame;

static void traza(void)
{
    bool d = false;
    GI_DownId(g_jump_id, &d);
    if (g_t)
        snprintf(g_t->lines[g_t->n++], sizeof g_t->lines[0],
                 "f%03d salto=%d", g_frame, d ? 1 : 0);
}

static void frame(void)
{
    g_frame++;
    GI_Update();
    traza();
}

static void init(const char *path_save, int load_profile, Traza *t)
{
    GIConfig ic = { 0, 0, 0 };
    GSvConfig sc = { 0 };
    sc.path = path_save;
    g_t = t;
    g_frame = 0;
    if (GI_Init(&ic) != GIN_OK) { printf("DEMO_ERROR GI_Init\n"); return; }
    if (GSv_Init(&sc) != GSV_OK) { printf("DEMO_ERROR GSv_Init\n"); return; }
    g_kb = GI_AddSource("teclado", 16, 0);
    int pad = GI_AddSource("gamepad", 16, 2);
    (void)pad;
    g_jump_id = GI_AddAction("saltar");
    if (load_profile) {
        CHECK(GSv_Load() == GSV_OK, "save presente");
        uint8_t buf[256];
        uint32_t n = GSv_GetBytes("bindings", buf, sizeof buf);
        CHECK(n > 0, "perfil leído del save");
        CHECK(GI_LoadBindings(buf, n) == GIN_OK, "perfil aplicado");
    } else {
        CHECK(GI_Bind(g_jump_id, g_kb, 3, false) == GIN_OK, "saltar = tecla 3");
        CHECK(GI_Bind(g_jump_id, PAD, 0, false) == GIN_OK, "saltar = botón A pad");
    }
}

static void cerrar(void)
{
    GI_Shutdown();
    GSv_Shutdown();
    g_t = NULL;
}

static bool jump_active(void)
{
    bool d = false;
    GI_DownId(g_jump_id, &d);
    return d;
}

int main(void)
{
    printf("== A2: remap en vivo persiste (ginput × gsave) ==\n");
    remove(PATH_SAVE);

    /* ---- SESIÓN 1: jugar, remap en vivo, persistir ---- */
    Traza t1;
    memset(&t1, 0, sizeof t1);
    init(PATH_SAVE, 0, &t1);
    GI_SetButton(g_kb, 3, true);
    frame();
    GI_SetButton(g_kb, 3, false);
    frame();
    CHECK(jump_active() == false, "tecla 3 liberada: sin salto");
    while (g_frame < 20) frame();
    GI_UnbindAll(g_jump_id);
    CHECK(GI_Bind(g_jump_id, g_kb, 7, false) == GIN_OK, "REMAP vivo: tecla 7");
    CHECK(GI_Bind(g_jump_id, PAD, 0, false) == GIN_OK, "remap conserva el pad");
    GI_SetButton(g_kb, 7, true);
    frame();
    CHECK(jump_active(), "tecla 7 salta tras el remap");
    GI_SetButton(g_kb, 7, false);
    frame();
    GI_SetButton(g_kb, 3, true);
    frame();
    CHECK(jump_active() == false, "tecla 3 muerta tras el remap");
    GI_SetButton(g_kb, 3, false);
    frame();
    uint8_t profile[256];
    uint32_t nb = GI_SerializeBindings(profile, sizeof profile);
    CHECK(nb > 0, "perfil serializable");
    CHECK(GSv_SetBytes("bindings", profile, nb) == GSV_OK, "perfil a gsave");
    CHECK(GSv_Commit() == GSV_OK, "commit a disco");
    printf("sesión 1: %d frames, remap en frame 20, perfil %u bytes\n",
           t1.n, (unsigned)nb);
    cerrar();

    /* ---- SESIÓN 2: nuevo mundo, SOLO carga del perfil ---- */
    Traza t2;
    memset(&t2, 0, sizeof t2);
    init(PATH_SAVE, 1, &t2);
    GI_SetButton(g_kb, 7, true);
    frame();
    CHECK(jump_active(), "sesión 2: tecla 7 salta (remap persistió)");
    GI_SetButton(g_kb, 7, false);
    frame();
    GI_SetButton(g_kb, 3, true);
    frame();
    CHECK(jump_active() == false, "sesión 2: tecla 3 sigue muerta");
    GI_SetButton(g_kb, 3, false);
    frame();
    printf("sesión 2: %d frames (sin remap: cargado del save)\n", t2.n);
    cerrar();

    /* ---- GEMELOS: dos sesiones frescas idénticas, sin save ---- */
    remove(PATH_SAVE);
    Traza g1, g2;
    memset(&g1, 0, sizeof g1);
    memset(&g2, 0, sizeof g2);
    for (int w = 0; w < 2; w++) {
        remove(PATH_SAVE);
        Traza *tw = w ? &g2 : &g1;
        init(PATH_SAVE, 0, tw);
        GI_SetButton(g_kb, 3, true); frame(); frame();
        while (g_frame < 20) frame();
        GI_UnbindAll(g_jump_id);
        GI_Bind(g_jump_id, g_kb, 7, false);
        GI_Bind(g_jump_id, PAD, 0, false);
        GI_SetButton(g_kb, 7, true); frame(); frame();
        GI_SetButton(g_kb, 7, false);
        cerrar();
    }
    CHECK(memcmp(&g1, &g2, sizeof g1) == 0, "gemelos: guion ×2 idéntico (memcmp)");
    if (memcmp(&g1, &g2, sizeof g1) != 0)
        for (int i = 0; i < 80; i++)
            if (memcmp(g1.lines[i], g2.lines[i], 48) != 0)
                printf("  diff línea %d: |%s| vs |%s|\n", i, g1.lines[i], g2.lines[i]);

    printf("checks=%d fallos=%d\n", g_checks, g_fail);
    if (g_fail == 0) printf("DEMO_OK\n");
    return g_fail ? 1 : 0;
}

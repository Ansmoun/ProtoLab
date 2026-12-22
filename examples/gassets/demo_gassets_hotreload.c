/* gassets — demo headless S2: hot-reload EN VIVO de una textura editada.
 * Ficheros REALES en build/hot_demo/ escritos por la propia demo; el reloj
 * (mtime) es INYECTADO por la demo (avanza un paso por "frame" del editor),
 * la lectura es la real (fread). Determinista, sin raylib. */
#define _POSIX_C_SOURCE 200809L
#include "gassets_host.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define DIR "build/hot_demo"

typedef struct { char eventos[32][48]; int n; } Log;

static void r_log(int id, uint32_t ver, void *user)
{
    Log *l = (Log *)user;
    snprintf(l->eventos[l->n++], sizeof l->eventos[0], "%s v%u", GA_Name(id), ver);
}

/* reloj inyectado: el "frame" del editor es la fuente del mtime */
static uint64_t g_frame = 1000;
static int fake_stat(const char *path, uint64_t *mt)
{
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    *mt = g_frame;
    return 0;
}

static void asegura_dir(const char *d) { mkdir(d, 0755); }

static void escribe(const char *path, const char *contenido)
{
    FILE *f = fopen(path, "wb");
    if (!f) { printf("DEMO_ERROR: no puedo escribir %s\n", path); return; }
    fwrite(contenido, 1, strlen(contenido), f);
    fclose(f);
}

int main(void)
{
    GAConfig cfg = { 0, 0 };
    GA_HOST_Config hc = { 0, 0 };
    if (GA_Init(&cfg) != 0) return 1;
    if (GA_HOST_Init(&hc) != 0) return 1;
    GA_HOST_SetStatFn(fake_stat);            /* reloj inyectado, lectura real */
    asegura_dir("build"); asegura_dir(DIR);
    asegura_dir(DIR "/tex"); asegura_dir(DIR "/mat"); asegura_dir(DIR "/ui");

    printf("FASE 1: vigiar 4 ficheros y montar el manifiesto — atlas <- tex <- material, ui <- atlas\n");
    escribe(DIR "/atlas.pak", "ATLAS-BIN-V1");
    escribe(DIR "/tex/hero.png", "HERO-PIXELS-V1");
    escribe(DIR "/mat/hero.mat", "MATERIAL-V1");
    escribe(DIR "/ui/hud.png", "HUD-V1");
    int atlas = GA_HOST_Watch(DIR "/atlas.pak");
    int tex   = GA_HOST_Watch(DIR "/tex/hero.png");
    int mat   = GA_HOST_Watch(DIR "/mat/hero.mat");
    int ui    = GA_HOST_Watch(DIR "/ui/hud.png");
    GA_Depend(tex, atlas);
    GA_Depend(mat, tex);
    GA_Depend(ui, atlas);
    printf("ids estables por path: atlas=%d tex=%d mat=%d ui=%d\n", atlas, tex, mat, ui);

    printf("FASE 2: primer tick (frame %llu) — cargas iniciales v1 en orden de registro\n",
           (unsigned long long)g_frame);
    uint32_t pub = 0;
    GA_HOST_Tick(&pub);
    printf("primer tick: %u cargas iniciales (v1 en orden de registro)\n", pub);
    Log l0 = { { { 0 } }, 0 };
    GA_DrainReloads(r_log, &l0);
    for (int i = 0; i < l0.n; i++) printf("  %s\n", l0.eventos[i]);

    printf("FASE 3: tick sin edición — cero churn (mtime igual)\n");
    GA_HOST_Tick(&pub);
    printf("publishes=%u versiones: tex=%u mat=%u\n", pub, GA_Version(tex), GA_Version(mat));

    printf("FASE 4: el artista EDITA la textura y guarda (frame %llu) — recarga EN VIVO\n",
           (unsigned long long)++g_frame);
    escribe(DIR "/tex/hero.png", "HERO-PIXELS-V2-EDITADA");
    GA_HOST_Tick(&pub);
    printf("publishes=%u tex ahora v%u; sucios=%u (tex + mat por dependencia)\n",
           pub, GA_Version(tex), GA_Stats()->dirtyNow);
    uint32_t sz = 0;
    const char *b = (const char *)GA_Bytes(tex, &sz);
    printf("el juego ya sirviendo: '%.*s' (%u bytes)\n", b ? (int)sz : 0, b ? b : "", sz);
    Log l1 = { { { 0 } }, 0 };
    GA_DrainReloads(r_log, &l1);
    for (int i = 0; i < l1.n; i++) printf("  %s\n", l1.eventos[i]);

    printf("FASE 5: touch sin cambios (guardar igual no genera churn)\n");
    escribe(DIR "/tex/hero.png", "HERO-PIXELS-V2-EDITADA");
    GA_HOST_Tick(&pub);
    printf("publishes=%u tex sigue v%u\n", pub, GA_Version(tex));

    printf("FASE 6: dos ediciones en el MISMO frame (atlas + hud) — orden de id\n");
    ++g_frame;
    escribe(DIR "/atlas.pak", "ATLAS-BIN-V2");
    escribe(DIR "/ui/hud.png", "HUD-V2");
    GA_HOST_Tick(&pub);
    printf("publishes=%u (atlas v%u, hud v%u; tex, mat y ui sucios por atlas)\n",
           pub, GA_Version(atlas), GA_Version(ui));
    Log l2 = { { { 0 } }, 0 };
    GA_DrainReloads(r_log, &l2);
    for (int i = 0; i < l2.n; i++) printf("  %s\n", l2.eventos[i]);

    printf("FASE 7: determinismo — dos mundos gemelos, memcmp\n");
    GA_HOST_Shutdown();
    GA_Shutdown();
    {
        static char ca[4096], cb[4096];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            GAConfig c2 = { 16, 0 };
            GA_HOST_Config h2 = { 8, 0 };
            if (GA_Init(&c2) != 0 || GA_HOST_Init(&h2) != 0) return 1;
            GA_HOST_SetStatFn(fake_stat);
            int t = GA_HOST_Watch(DIR "/tex/hero.png");
            GA_Depend(GA_Id("mat"), t);
            escribe(DIR "/tex/hero.png", "HERO-PIXELS-V1");
            uint32_t p1 = 0;
            GA_HOST_Tick(&p1);                    /* carga inicial v1 */
            escribe(DIR "/tex/hero.png", "HERO-PIXELS-V2-EDITADA");
            ++g_frame;
            GA_HOST_Tick(&p1);                    /* edición en vivo */
            Log lg = { { { 0 } }, 0 };
            GA_DrainReloads(r_log, &lg);
            off += (size_t)snprintf(dst + off, 64, "pub=%u v=%u,%u\n", p1,
                    GA_Version(t), GA_Version(GA_Find("mat")));
            for (int i = 0; i < lg.n; i++)
                off += (size_t)snprintf(dst + off, 56, "%s\n", lg.eventos[i]);
            GA_HOST_Shutdown();
            GA_Shutdown();
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        printf("mundos gemelos: %s\n", ig ? "IDÉNTICOS (memcmp)" : "DIVERGENTES");
        if (!ig) { printf("A=|%s|\nB=|%s|\n", ca, cb); return 1; }
    }

    printf("DEMO_OK\n");
    return 0;
}

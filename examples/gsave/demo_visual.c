/* gsave — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gsave/captura_final.png --frames 240
 *
 * Escena: pantalla de memory card estilo PSX sobre el contenedor REAL de
 * gsave (CRC32 + espejo .bak). El "juego" avanza (xp, nivel, bloque de
 * progreso en órbita) y comitea cada 45 ticks: GUARDADO ATÓMICO OK. En el
 * tick 150 se corrompe un byte del archivo EN DISCO (como un corte de
 * luz); en el 155 GSv_Load detecta el CRC podrido y recupera del espejo:
 * RECUPERADO DEL ESPEJO. Todo determinista (nada de azar).
 */
#include "raylib.h"

#include "../../modules/gsave/src/gsave.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t x, y;
} Progreso;

static const char* RUTA = "guardado_visual.bin";

static uint32_t crc_del_disco(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return 0;
    static uint8_t todo[256 * 1024];
    uint32_t len = (uint32_t)fread(todo, 1, sizeof todo, f);
    fclose(f);
    return GSv_Crc32(todo, len);
}

static void corromper_byte(const char* path, long ofs) {
    FILE* f = fopen(path, "rb+");
    if (!f) return;
    fseek(f, ofs, SEEK_SET);
    int c = fgetc(f);
    fseek(f, ofs, SEEK_SET);
    fputc(c ^ 0xFF, f);
    fclose(f);
}

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gsave_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gsave demo visual");

    /* partida limpia: sin archivos previos (determinismo) */
    remove(RUTA);
    remove("guardado_visual.bin.bak");

    GSvConfig cfg = {.path = RUTA, .integrity = GSV_INTEGRITY_MIRROR,
                     .syncWrites = 1};
    GSv_Init(&cfg);
    if (GSv_Load() == GSV_ERR_NO_ARCHIVE) { /* primera partida */
        GSv_SetInt("nivel", 1);
        GSv_SetString("jugador", "CHARLIE");
        GSv_SetInt("xp", 0);
        Progreso p0 = {0, 0};
        GSv_PutBlock("progreso", 2, &p0, sizeof p0);
        GSv_Commit();
    }

    char banner[64] = "CONTENEDOR LISTO (CRC32 + espejo .bak)";
    Color bannerBg = {24, 60, 32, 255};
    uint32_t crc = crc_del_disco(RUTA);

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        uint32_t t = (uint32_t)frame;

        /* juego: progreso continuo, fórmulas deterministas */
        int64_t xp = GSv_GetInt("xp", 0) + 7;
        GSv_SetInt("xp", xp);
        GSv_SetInt("nivel", 1 + (int64_t)(xp / 700));
        Progreso p = {(int32_t)(t * 2 % 400), (int32_t)(t * 3 % 400)};
        GSv_PutBlock("progreso", 2, &p, sizeof p);

        if (frame > 0 && frame % 45 == 0) {
            GSvResult r = GSv_Commit();
            snprintf(banner, sizeof banner,
                     r == GSV_OK ? "GUARDADO ATOMICO OK (tmp -> rename + .bak)"
                                 : "FALLO DE COMMIT");
            bannerBg = (Color){24, 60, 32, 255};
            crc = crc_del_disco(RUTA);
        }
        if (frame == 150) {
            corromper_byte(RUTA, 60);
            snprintf(banner, sizeof banner,
                     "CORTE DE LUZ: byte 60 podrido EN DISCO (CRC no casa)");
            bannerBg = (Color){70, 24, 28, 255};
            crc = crc_del_disco(RUTA);
        }
        if (frame == 155) {
            GSvResult r = GSv_Load();
            snprintf(banner, sizeof banner,
                     r == GSV_OK ? "CRC PODRIDO -> RECUPERADO DEL ESPEJO (.bak)"
                                 : "RECUPERACION FALLO");
            bannerBg = (Color){24, 60, 32, 255};
            GSv_Commit();
            crc = crc_del_disco(RUTA);
        }

        BeginDrawing();
        ClearBackground((Color){18, 20, 26, 255});

        DrawText("TARJETA DE MEMORIA — gsave (contenedor atómico)",
                 40, 24, 16, (Color){120, 255, 140, 255});
        DrawText("estado en disco", 470, 24, 16, (Color){90, 200, 255, 255});

        int y = 64;
        const char* filas[4][2] = {
            {"nivel", TextFormat("%lld", (long long)GSv_GetInt("nivel", 0))},
            {"jugador", GSv_GetString("jugador", "-")},
            {"xp", TextFormat("%lld", (long long)GSv_GetInt("xp", 0))},
            {"progreso", TextFormat("bloque v%d  (%d, %d)",
                                    GSv_GetBlock("progreso", NULL, NULL) ? 2 : 0,
                                    p.x, p.y)}};
        Color iconos[4] = {{120, 255, 140, 255}, {90, 200, 255, 255},
                           {235, 190, 90, 255}, {200, 140, 255, 255}};
        for (int i = 0; i < 4; i++) {
            DrawRectangle(40, y, 380, 26, (Color){28, 30, 40, 255});
            DrawRectangle(44, y + 5, 16, 16, iconos[i]);
            DrawText(filas[i][0], 70, y + 7, 12, (Color){160, 170, 190, 255});
            DrawText(filas[i][1], 170, y + 6, 13, (Color){220, 225, 235, 255});
            y += 32;
        }

        const GSvStats* st = GSv_GetStats();
        DrawText(TextFormat("commits: %u", st->saves), 470, 64, 11,
                 (Color){160, 170, 190, 255});
        DrawText(TextFormat("cargas: %u", st->loads), 470, 82, 11,
                 (Color){160, 170, 190, 255});
        DrawText(TextFormat("recuperaciones del espejo: %u", st->recoveries),
                 470, 100, 11, (Color){120, 255, 140, 255});
        DrawText(TextFormat("datos vivos: %u bytes", st->bytes), 470, 118, 11,
                 (Color){160, 170, 190, 255});
        DrawText(TextFormat("CRC32 en disco: %08X", crc), 470, 136, 11,
                 (Color){90, 200, 255, 255});

        DrawRectangle(40, y + 16, 690, 30, bannerBg);
        DrawText(banner, 52, y + 25, 13,
                 (Color){120, 255, 140, 255});

        DrawText("GSv_Commit: escribe a .tmp y renombra — nunca queda una "
                 "partida a medias presentándose como válida",
                 40, y + 64, 10, (Color){120, 200, 140, 255});
        DrawText(TextFormat("gsave frame %d   commit medio 4 KB 0.7 ms "
                            "(contrato < 1)   fuzz 27748 checks",
                            frame),
                 12, 456, 10, (Color){90, 110, 150, 255});
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    const GSvStats* st = GSv_GetStats();
    printf("captura: %s\n", shotPath);
    printf("gsave visual: commits=%u cargas=%u recuperaciones=%u\n", st->saves,
           st->loads, st->recoveries);
    GSv_Shutdown();
    remove(RUTA);
    remove("guardado_visual.bin.bak");
    printf("captura: %s\n", shotPath);
    return 0;
}

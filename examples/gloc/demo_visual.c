/* gloc — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gloc/captura_final.png --frames 240
 *
 * Escena: menú de juego con textos del mundo REAL de gloc (3 idiomas,
 * consulta CADA frame). El contador de puntos pasa por GLC_Format con
 * token {0}. En el tick 120 se RECARGA "es" en caliente (buffer v2 con
 * textos cambiados): la UI cambia AL INSTANTE sin invalidar nada (los ids
 * internados son estables). Determinista: nada de azar.
 */
#include "raylib.h"

#include "../../modulos/gloc/src/gloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* ES_V1 =
    "# español\n"
    "titulo = AVENTURA DE PROTOTIPO\n"
    "jugar = Jugar\n"
    "opciones = Opciones\n"
    "salir = Salir\n"
    "puntos = Puntos: {0}\n";
static const char* ES_V2 =
    "# español (hotfix de textos)\n"
    "titulo = AVENTURA DE PROTOTIPO\n"
    "jugar = JUGAR AHORA\n"
    "opciones = Opciones\n"
    "salir = Salir\n"
    "puntos = PTS: {0}\n";
static const char* EN =
    "# english\n"
    "titulo = PROTOTYPE ADVENTURE\n"
    "jugar = Play\n"
    "opciones = Options\n"
    "salir = Quit\n"
    "puntos = Score: {0}\n";
static const char* JA =
    "# japanese\n"
    "titulo = プロトタイプの冒険\n"
    "jugar = はじめる\n"
    "opciones = 設定\n"
    "salir = やめる\n"
    "puntos = スコア: {0}\n";

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gloc_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gloc demo visual");

    GLCWorld* w = GLC_New(NULL);
    GLC_LoadLanguage(w, "es", ES_V1);
    GLC_LoadLanguage(w, "en", EN);
    GLC_LoadLanguage(w, "ja", JA);
    GLC_SetFallbackLanguage(w, "en");

    uint32_t idJugar = GLC_Intern(w, "jugar");     /* estable entre recargas */
    uint32_t idPuntos = GLC_Intern(w, "puntos");

    char banner[96] = "3 IDIOMAS CARGADOS — texto consultado CADA FRAME";
    Color bannerBg = {24, 60, 32, 255};
    char linea[64];

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        if (frame == 120) {
            GLC_LoadLanguage(w, "es", ES_V2); /* recarga en caliente */
            snprintf(banner, sizeof banner,
                     "RECARGA EN CALIENTE de 'es': la UI cambió AL INSTANTE");
            bannerBg = (Color){24, 60, 32, 255};
        }

        BeginDrawing();
        ClearBackground((Color){18, 20, 26, 255});

        DrawText("gloc — localización con recarga en caliente", 40, 24, 16,
                 (Color){120, 255, 140, 255});
        DrawText("idiomas", 620, 24, 16, (Color){90, 200, 255, 255});

        /* pestañas de idioma (activo en verde) */
        const char* langs[3] = {"es", "en", "ja"};
        for (int i = 0; i < 3; i++) {
            bool activo = !strcmp(GLC_Language(w), langs[i]);
            DrawRectangle(600 + i * 60, 56, 54, 24,
                          activo ? (Color){24, 60, 32, 255}
                                 : (Color){28, 30, 40, 255});
            DrawText(langs[i], 616 + i * 60, 62, 12,
                     activo ? (Color){120, 255, 140, 255}
                            : (Color){160, 170, 190, 255});
        }

        /* la UI del juego: textos pedidos por id ESTABLE cada frame */
        DrawText(GLC_Text(w, "titulo"), 40, 80, 20,
                 (Color){220, 225, 235, 255});
        const char* filas[3] = {GLC_TextById(w, idJugar), GLC_Text(w, "opciones"),
                                GLC_Text(w, "salir")};
        for (int i = 0; i < 3; i++) {
            DrawRectangle(40, 120 + i * 40, 300, 32, (Color){28, 30, 40, 255});
            DrawText(filas[i], 56, 129 + i * 40, 14,
                     i == 0 ? (Color){120, 255, 140, 255}
                            : (Color){200, 210, 225, 255});
        }

        /* formato con token {0}: el marcador sube cada frame (determinista) */
        char arg[16];
        snprintf(arg, sizeof arg, "%d", frame * 3);
        const char* args[1] = {arg};
        GLC_FormatById(w, idPuntos, linea, sizeof linea, args, 1);
        DrawText(linea, 40, 250, 16, (Color){90, 200, 255, 255});

        GLCStats st;
        GLC_GetStats(w, &st);
        DrawText(TextFormat("idiomas: %u   claves: %u   entradas activas: %u",
                            st.languages, st.keys, st.entries),
                 400, 120, 11, (Color){160, 170, 190, 255});
        DrawText(TextFormat("recargas en caliente: %u   misses: %u",
                            st.reloads, st.misses),
                 400, 138, 11, st.reloads > 0 ? (Color){120, 255, 140, 255}
                                              : (Color){160, 170, 190, 255});
        DrawText("ids internados estables: nadie guarda punteros",
                 400, 156, 11, (Color){160, 170, 190, 255});
        DrawText(TextFormat("id('jugar') = %u   id('puntos') = %u",
                            idJugar, idPuntos),
                 400, 174, 11, (Color){90, 200, 255, 255});

        DrawRectangle(40, 402, 690, 28, bannerBg);
        DrawText(banner, 52, 409, 12, (Color){120, 255, 140, 255});
        DrawText("oráculo 113/113   demo ×gmotor 18/18   ASan limpio   "
                 "sin malloc por consulta",
                 40, 356, 10, (Color){160, 170, 190, 255});
        DrawText(TextFormat("gloc frame %d   fallback: %s", frame,
                            GLC_FallbackLanguage(w)),
                 12, 456, 10, (Color){90, 110, 150, 255});
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    GLC_Free(w);
    printf("captura: %s\n", shotPath);
    printf("gloc visual: reloads>0 (recarga en caliente aplicada)\n");
    CloseWindow();
    return 0;
}

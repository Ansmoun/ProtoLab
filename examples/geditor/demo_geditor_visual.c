/* demo_geditor_visual.c — demo visual autónoma de geditor (protocolo de
 * madurez): la sesión de edición EN VIVO del demo-oráculo S4 RENDERIZADA.
 * Un jugador patrulla/persegue según lo que el inspector manda cada frame
 * (GED_SetFloat/GED_SetEnum/GED_Undo/GED_Redo en frames guionizados) y la
 * TRAYECTORIA dibulada muestra el efecto de cada edición: rebote en el
 * muro (patrulla), oscilación al objetivo (perseguir), y el cambio de
 * rumbo tras undo/redo. Núcleo geditor decide; esto solo pinta.
 * Determinista: dt = 1.0, velocidades enteras, sin reloj del sistema.
 * --shot <ruta> [--frames N]: captura PNG al terminar (tras EndDrawing). */
#include "ged.h"
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN_W 960
#define WIN_H 540
#define FRAMES 180
#define X_MAX 50.0f
#define TARGET 200.0f
#define SCALA 3.2f

enum { MODE_PATRULLA = 0, MODE_PERSEGUIR = 1 };

typedef struct {
    int frame, ent;
    float x, dir;
    float traj[FRAMES];
    int mode[FRAMES];
} World;

static void simular(World *w)
{
    float vel = 0.0f;
    int mode = 0;
    GED_GetFloat(w->ent, 0, "velocidad", &vel);
    GED_GetEnum(w->ent, 0, "modo", &mode);
    w->mode[w->frame >= 1 && w->frame <= FRAMES ? w->frame - 1 : 0] = mode;
    if (mode == MODE_PATRULLA) {
        w->x += vel * w->dir;
        if (w->x >= X_MAX) { w->x = X_MAX; w->dir = -1.0f; }
        if (w->x <= 0.0f)  { w->x = 0.0f;  w->dir = 1.0f; }
    } else {
        w->x += (w->x < TARGET) ? vel : -vel;
        if (w->x >= TARGET) w->x = TARGET;
        if (w->x <= 0.0f)   w->x = 0.0f;
    }
}

static void setup(World *w)
{
    GED_Init();
    GED_Schema s;
    memset(&s, 0, sizeof s);
    strcpy(s.name, "jugador");
    s.prop_count = 3;
    strcpy(s.props[0].name, "velocidad"); s.props[0].type = GED_T_FLOAT;
    strcpy(s.props[1].name, "vida");      s.props[1].type = GED_T_INT;
    strcpy(s.props[2].name, "modo");      s.props[2].type = GED_T_ENUM;
    strcpy(s.props[2].enum_names[0], "patrulla");
    strcpy(s.props[2].enum_names[1], "perseguir");
    s.props[2].enum_count = 2;
    GED_RegisterSchema(&s);
    w->ent = GED_AddEntity("jugador");
    GED_AddComp(w->ent, 0);
    GED_Select(w->ent);
    GED_SetFloat(w->ent, 0, "velocidad", 1.0f);
    GED_SetEnum(w->ent, 0, "modo", MODE_PATRULLA);
    GED_SetInt(w->ent, 0, "vida", 3);
    GED_ClearDirty(w->ent);
    w->frame = 0; w->x = 0.0f; w->dir = 1.0f;
}

int main(int argc, char **argv)
{
    int shot = 0, frames = FRAMES;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }
    if (frames > FRAMES) frames = FRAMES;

    static World w;
    memset(&w, 0, sizeof w);
    setup(&w);

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_W, WIN_H, "geditor: inspector en vivo");
    SetTargetFPS(0);
    char editando[64] = "";

    while (!WindowShouldClose() && (!shot || w.frame < frames)) {
        w.frame++;
        editando[0] = '\0';
        if (w.frame == 30)  { GED_SetFloat(w.ent, 0, "velocidad", 4.0f); strcpy(editando, "SET velocidad=4"); }
        if (w.frame == 60)  { GED_SetEnum(w.ent, 0, "modo", MODE_PERSEGUIR); strcpy(editando, "SET modo=perseguir"); }
        if (w.frame == 90)  { GED_SetFloat(w.ent, 0, "velocidad", 1.0f); strcpy(editando, "SET velocidad=1"); }
        if (w.frame == 120) { GED_Undo(); strcpy(editando, "UNDO (vel vuelve a 4)"); }
        if (w.frame == 150) { GED_Redo(); strcpy(editando, "REDO (vel vuelve a 1)"); }
        simular(&w);
        if (w.frame >= 1 && w.frame <= FRAMES) w.traj[w.frame - 1] = w.x;

        float vel = 0.0f; int mode = 0, health = 0;
        GED_GetFloat(w.ent, 0, "velocidad", &vel);
        GED_GetEnum(w.ent, 0, "modo", &mode);
        GED_GetInt(w.ent, 0, "vida", &health);

        BeginDrawing();
        ClearBackground((Color){ 18, 20, 28, 255 });

        /* pista: y=330; mundo x 0..250 -> pantalla 60..860 */
        DrawLine(60, 330, 860, 330, (Color){ 70, 78, 96, 255 });
        DrawLine((int)(60 + X_MAX * SCALA), 290, (int)(60 + X_MAX * SCALA), 370,
                 (Color){ 200, 80, 80, 255 });          /* muro */
        DrawLine((int)(60 + TARGET * SCALA), 290, (int)(60 + TARGET * SCALA), 370,
                 (Color){ 90, 200, 120, 255 });         /* objetivo */
        for (int f = 0; f < w.frame && f < FRAMES; f++) {
            int past = w.frame - f;
            if (past > 90) continue;
            Color c = (w.mode[f] == MODE_PERSEGUIR)
                    ? (Color){ 90, 200, 120, 255 } : (Color){ 80, 170, 220, 255 };
            c.a = (unsigned char)(255 - past * 2);
            DrawCircle((int)(60 + w.traj[f] * SCALA), 330, 3.0f, c);
        }
        int px = (int)(60 + w.x * SCALA);
        DrawRectangle(px - 8, 330 - 12, 16, 24, (Color){ 240, 200, 70, 255 });
        DrawCircleLines(px, 330, 16.0f, (Color){ 255, 230, 140, 255 });

        /* panel inspector (lo que el núcleo geditor sostiene) */
        DrawText(TextFormat("inspector: entidad %d seleccionada", w.ent),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText(TextFormat("velocidad: %.1f   modo: %s   vida: %d",
                            vel, mode ? "perseguir" : "patrulla", health),
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        if (editando[0])
            DrawText(TextFormat(">> EDICION EN VIVO: %s", editando),
                     12, 56, 16, (Color){ 255, 210, 90, 255 });
        DrawText("muro (rojo) y objetivo (verde); estela: azul=patrulla verde=perseguir",
                 12, WIN_H - 28, 16, (Color){ 150, 160, 190, 255 });
        EndDrawing();
    }

    if (shot) TakeScreenshot(shotPath);
    CloseWindow();
    if (shot) printf("captura: %s (frame %d, x=%.1f)\n", shotPath, w.frame, w.x);
    return 0;
}

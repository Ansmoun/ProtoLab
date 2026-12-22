/* gnet — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gnet/captura_final.png --frames 240
 *
 * Escena: dos peers reales del núcleo enlazados por el loopback
 * determinista (latencia 1, pérdida 1/7). El HOST publica 4 entidades en
 * órbitas; el CLIENTE replica con FULL/DELTA + resync. Cada frame = 1 tick
 * de red (determinista). Se dibuja el estado de ambos lado a lado (barras
 * por id), la convergencia (cliente == host) y los contadores del cable.
 */
#include "raylib.h"

#include "../../modules/gnet/src/gnet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NIDS 4

static void barra(int x, int y, int w, int32_t v, int32_t vmax, Color c) {
    int len = (int)((float)w * ((float)v / (float)vmax));
    if (len < 0) len = 0;
    if (len > w) len = w;
    DrawRectangle(x, y, w, 14, (Color){34, 37, 46, 255});
    DrawRectangle(x, y, len, 14, c);
}

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gnet_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gnet demo visual");

    GNETPeer* h = GNET_PeerNew(NULL);
    GNETPeer* c = GNET_PeerNew(NULL);
    GNETWireCfg w = {.latencyTicks = 1, .loseEvery = 7};
    GNET_Link(h, c, &w);
    GNETSnapCfg cfg = {.fullEvery = 8, .maxIds = NIDS};
    GNET_SnapHostStart(h, &cfg);
    GNET_SnapClientStart(c, &cfg);

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        uint32_t t = (uint32_t)frame;

        /* juego del host: 4 entidades en órbitas (fórmulas, no azar) */
        GNET_SnapHostPublish(h, 0, (int32_t)(t * 2 % 400));
        GNET_SnapHostPublish(h, 1, -(int32_t)(t * 3 % 400));
        GNET_SnapHostPublish(h, 2, (int32_t)(t / 2 % 400));
        GNET_SnapHostPublish(h, 3, (int32_t)(t * 11 % 400));

        GNET_SnapHostTick(h);
        GNET_PeerTick(h);
        GNET_PeerTick(c);
        GNET_SnapClientTick(c);

        BeginDrawing();
        ClearBackground((Color){18, 20, 26, 255});

        DrawText("HOST (verdad)", 40, 24, 16, (Color){120, 255, 140, 255});
        DrawText("CLIENTE (réplica por el cable malo)", 430, 24, 16,
                 (Color){90, 200, 255, 255});

        int32_t vh = 0, vc = 0;
        int iguales = 0;
        for (int i = 0; i < NIDS; i++) {
            GNET_SnapHostGet(h, (uint16_t)i, &vh);
            bool listo = GNET_SnapClientGet(c, (uint16_t)i, &vc);
            barra(40, 60 + i * 30, 300, vh, 400, (Color){120, 255, 140, 255});
            barra(430, 60 + i * 30, 300, listo ? vc : 0, 400,
                  (Color){90, 200, 255, 255});
            DrawText(TextFormat("id %d", i), 700, 62 + i * 30, 10,
                     (Color){160, 170, 190, 255});
            if (listo && vh == vc) iguales++;
        }

        bool conv = (iguales == NIDS)
                    && GNET_SnapClientSeq(c) == GNET_SnapHostSeq(h);
        DrawRectangle(40, 190, 690, 30,
                      conv ? (Color){24, 60, 32, 255}
                           : (Color){60, 52, 24, 255});
        DrawText(conv ? "CONVERGIDO: cliente == host, seq sincronizadas"
                      : "replicando por el cable malo (FULL/DELTA + resync)...",
                 52, 199, 14,
                 conv ? (Color){120, 255, 140, 255}
                      : (Color){235, 190, 90, 255});

        const GNETStats* sh = GNET_Stats(h);
        const GNETStats* sc = GNET_Stats(c);
        DrawText(TextFormat(
                     "cable: latencia 1, pérdida 1/7 (determinista)   "
                     "host: seq %u   cliente: seq %u",
                     GNET_SnapHostSeq(h), GNET_SnapClientSeq(c)),
                 40, 240, 10, (Color){160, 170, 190, 255});
        DrawText(TextFormat(
                     "host tx: %u paquetes / %u bytes   perdidos: %u   "
                     "retransmisiones: %u",
                     sh->sent, sh->bytesOut, sh->droppedLost, sh->retransmits),
                 40, 256, 10, (Color){160, 170, 190, 255});
        DrawText(TextFormat(
                     "cliente rx: %u paquetes / %u bytes   corrompidos "
                     "descartados: %u",
                     sc->delivered, sc->bytesIn, sc->droppedCorrupt),
                 40, 272, 10, (Color){160, 170, 190, 255});

        /* troceado de la barra: marca del último FULL y de los DELTA */
        DrawText("FULL cada 8 ticks publicados; DELTA (solo cambios) entre "
                 "medias; hueco -> resync",
                 40, 300, 10, (Color){120, 200, 140, 255});
        DrawText(TextFormat("gnet frame %d   tick de 2 peers con 64 fiables "
                            "en vuelo <= 0.05 ms (oráculo)",
                            frame),
                 12, 456, 10, (Color){90, 110, 150, 255});
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    GNET_PeerFree(h);
    GNET_PeerFree(c);
    CloseWindow();
    printf("captura: %s\n", shotPath);
    return 0;
}

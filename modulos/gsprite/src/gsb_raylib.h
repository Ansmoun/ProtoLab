/* gsb_raylib.h — capa fina de gsprite: dibuja los lotes que el núcleo
 * ya decidió. Nada de decisión aquí: por lote liga la textura y dibuja
 * sus sprites en orden. El atlas/texturas del consumidor mapea tex→Texture2D. */
#ifndef GSB_RAYLIB_H
#define GSB_RAYLIB_H

#ifndef GSB_DISABLED
#include "gsb.h"
#include "raylib.h"

/* Dibuja todos los lotes del último GSB_End. textures[i] = Texture2D
 * para el tex id i (el host puede pasar NULL en entradas que no usa:
 * esos lotes se saltan). */
static void GSB_Draw(const GSB_Batcher *b, const Texture2D *textures)
{
    if (!b || !textures) return;
    for (int i = 0; i < GSB_BatchCount(b); i++) {
        const GSB_Batch *bt = GSB_BatchAt(b, i);
        if (!textures[bt->tex].id) continue;
        for (int k = 0; k < bt->count; k++) {
            const GSB_Sprite *s = GSB_SpriteAt(b, bt->first + k);
            Rectangle src = { s->u0, s->v0, s->u1 - s->u0, s->v1 - s->v0 };
            if (src.width == 0 || src.height == 0) {
                src = (Rectangle){ 0, 0, (float)textures[bt->tex].width,
                                        (float)textures[bt->tex].height };
            }
            Rectangle dst = { s->x, s->y, s->w, s->h };
            Vector2 org = { 0, 0 };
            DrawTexturePro(textures[bt->tex], src, dst, org, 0.0f, WHITE);
        }
    }
}

#else
typedef struct GSB_RaylibGhost { int unused; } GSB_RaylibGhost;
#endif /* GSB_DISABLED */
#endif /* GSB_RAYLIB_H */

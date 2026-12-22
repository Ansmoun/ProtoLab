/* hooks ∩ gphys — receta de composición declarada en README:
 * "una cadena que cuelga es gphys 8 + hooks". SOLO API pública de ambos:
 * gphys mueve los cuerpos; hooks lee su transformada por frame
 * (GH_SetHostTransform) y compone anclas/acoplamientos encima. Headless. */
#include "hooks.h"
#include "gphys.h"

#include <math.h>
#include <stdio.h>

static int g_total, g_fallan;

#define CHECK(cond)                                                       \
    do {                                                                  \
        g_total++;                                                        \
        if (!(cond)) {                                                    \
            g_fallan++;                                                   \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

static GHTransform transform_from_body(const GPBody* b) {
    GHTransform t = {{0, 0, 0}, {0, 0, 0, 1}, {1, 1, 1}};
    t.pos.x = b->x;
    t.pos.y = b->y;
    return t;
}

int main(void) {
    printf("== %s ∩ gphys — receta de composición ==\n\n", HOOKS_VERSION);

    GHConfig gc = {0};
    CHECK(GH_Init(&gc) == GH_OK);

    GPConfig pc = {0};
    pc.fixedDt = 1.0f / 60.0f;
    pc.gravityY = -9.8f;
    GPWorld* w = GP_WorldNew(&pc);
    CHECK(w != NULL);

    /* suelo + carro dinámico que avanza */
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 50;
    d.hy = 1;
    d.y = -1;
    CHECK(GP_AddBody(w, &d) != NULL);
    d.type = GP_DYNAMIC;
    d.mass = 2;
    d.hx = 1.5f;
    d.hy = 0.5f;
    d.y = 0.6f;
    d.vx = 4.0f;
    GPBody* carro = GP_AddBody(w, &d);
    CHECK(carro != NULL);

    /* cadena colgando de un punto alto fijo (el "grúa") */
    d.vx = 0; /* la cadena NO hereda el empujón del carro */
    d.type = GP_STATIC;
    d.shape = GP_SHAPE_CIRCLE;
    d.hx = 0.2f;
    d.x = 0;
    d.y = 12;
    GPBody* pivote = GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    GPBody* colga[3];
    for (int i = 0; i < 3; i++) {
        d.x = 0;
        d.y = 11.2f - i * 0.8f;
        colga[i] = GP_AddBody(w, &d);
        CHECK(colga[i] != NULL);
    }
    GPLinkDesc l = {0};
    l.a = pivote;
    l.b = colga[0];
    l.rest = 0.8f;
    CHECK(GP_LinkAdd(w, &l) != NULL);
    for (int i = 0; i < 2; i++) {
        l.a = colga[i];
        l.b = colga[i + 1];
        CHECK(GP_LinkAdd(w, &l) != NULL);
    }

    /* gemelo de gphys: misma simulación SIN hooks — para probar que
     * hooks no toca el estado físico (no intrusión) */
    GPWorld* wt = GP_WorldNew(&pc);
    d = (GPBodyDesc){0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 50;
    d.hy = 1;
    d.y = -1;
    GP_AddBody(wt, &d);
    d = (GPBodyDesc){0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_DYNAMIC;
    d.mass = 2;
    d.hx = 1.5f;
    d.hy = 0.5f;
    d.y = 0.6f;
    d.vx = 4.0f;
    GPBody* carro_t = GP_AddBody(wt, &d);
    d = (GPBodyDesc){0};
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_STATIC;
    d.hx = 0.2f;
    d.x = 0;
    d.y = 12;
    GPBody* pivote_t = GP_AddBody(wt, &d);
    d = (GPBodyDesc){0};
    d.shape = GP_SHAPE_CIRCLE;
    d.hx = 0.2f;
    d.type = GP_DYNAMIC;
    d.mass = 1;
    GPBody* colga_t[3];
    for (int i = 0; i < 3; i++) {
        d.x = 0;
        d.y = 11.2f - i * 0.8f;
        colga_t[i] = GP_AddBody(wt, &d);
    }
    l.a = pivote_t;
    l.b = colga_t[0];
    l.rest = 0.8f;
    GP_LinkAdd(wt, &l);
    for (int i = 0; i < 2; i++) {
        l.a = colga_t[i];
        l.b = colga_t[i + 1];
        GP_LinkAdd(wt, &l);
    }

    /* schema hooks: hospedador carro, morro (hardpoint delante), colga */
    GHDef ad = {0};
    ad.name = "carro";
    ad.parent = -1;
    ad.scale.x = ad.scale.y = ad.scale.z = 1;
    int idCarro = GH_Define(&ad);
    CHECK(idCarro >= 0);
    ad.name = "morro";
    ad.parent = idCarro;
    ad.pos.x = 2.5f; /* delante del morro del carro (hx = 1.5) */
    int idMuzzle = GH_Define(&ad);
    CHECK(idMuzzle >= 0);
    ad.name = "colga";
    ad.parent = -1;
    ad.pos.x = 0;
    int idColga = GH_Define(&ad);
    CHECK(idColga >= 0);

    /* acoplamientos: cámara rígida sobre el carro, estandarte con retardo */
    GHAttachDef at = {0};
    at.name = "cam_rigida";
    at.anchor = idCarro;
    at.pos.y = 3.0f;
    at.rot.w = 1;
    at.scale.x = at.scale.y = at.scale.z = 1;
    at.smooth = GH_RIGID;
    at.scaleMode = GH_SCALE_INHERIT;
    int idCam = GH_Attach(&at);
    CHECK(idCam >= 0);
    at.name = "estandarte";
    at.anchor = idCarro;
    at.pos.y = 1.2f;
    at.smooth = GH_SMOOTH;
    at.rate = 6.0f;
    int idEst = GH_Attach(&at);
    CHECK(idEst >= 0);

    /* bucle de juego: física primero, hospedadores, UNA pasada de hooks */
    float lag0 = -1;
    for (int f = 0; f < 120; f++) {
        GP_Step(w, 1.0f / 60.0f);
        GP_Step(wt, 1.0f / 60.0f);
        GHTransform tfCarro = transform_from_body(carro);
        GHTransform tfColga = transform_from_body(colga[2]);
        GH_SetHostTransform(idCarro, &tfCarro);
        GH_SetHostTransform(idColga, &tfColga);
        GH_Resolve(1.0f / 60.0f);
        if (f == 10) {
            const GHTransform* cam = GH_GetAttachWorld(idCam);
            const GHTransform* est = GH_GetAttachWorld(idEst);
            float dc = sqrtf((cam->pos.x - carro->x) * (cam->pos.x - carro->x) +
                             (cam->pos.y - (carro->y + 3)) *
                                 (cam->pos.y - (carro->y + 3)));
            float of = sqrtf((est->pos.x - carro->x) * (est->pos.x - carro->x) +
                             (est->pos.y - (carro->y + 1.2f)) *
                                 (est->pos.y - (carro->y + 1.2f)));
            CHECK(dc < 1e-4f); /* rígido: pegada al hueso */
            CHECK(of > 1e-3f); /* smooth: aún ARRIBA (retraso visible) */
            lag0 = of;
        }
    }

    /* 1. morro: ancla hija compone la posición del carro + offset local */
    const GHTransform* muzzle = GH_GetWorld(idMuzzle);
    CHECK(fabsf(muzzle->pos.x - (carro->x + 2.5f)) < 1e-4f);
    CHECK(fabsf(muzzle->pos.y - carro->y) < 1e-4f);
    float x2d, y2d, r2d, s2d;
    GH_Get2D(idMuzzle, &x2d, &y2d, &r2d, &s2d);
    CHECK(fabsf(x2d - muzzle->pos.x) < 1e-5f && fabsf(y2d - muzzle->pos.y) < 1e-5f);

    /* 2. colga: hospedador alimentado por el ÚLTIMO eslabón de la cadena */
    const GHTransform* colgaW = GH_GetWorld(idColga);
    CHECK(fabsf(colgaW->pos.x - colga[2]->x) < 1e-4f);
    CHECK(fabsf(colgaW->pos.y - colga[2]->y) < 1e-4f);
    CHECK(colga[2]->y < colga[0]->y); /* la cadena cuelga hacia abajo */

    /* 3. smooth converge cuando el objetivo SE DETIENE (paro del carro) */
    carro->vx = 0;
    carro_t->vx = 0;
    for (int f = 0; f < 120; f++) {
        GP_Step(w, 1.0f / 60.0f);
        GP_Step(wt, 1.0f / 60.0f);
        GHTransform tfCarro = transform_from_body(carro);
        GHTransform tfColga = transform_from_body(colga[2]);
        GH_SetHostTransform(idCarro, &tfCarro);
        GH_SetHostTransform(idColga, &tfColga);
        GH_Resolve(1.0f / 60.0f);
    }
    const GHTransform* est = GH_GetAttachWorld(idEst);
    float of2 = sqrtf((est->pos.x - carro->x) * (est->pos.x - carro->x) +
                      (est->pos.y - (carro->y + 1.2f)) *
                          (est->pos.y - (carro->y + 1.2f)));
    CHECK(of2 < lag0);   /* el retraso se DISIPA, no se acumula */
    CHECK(of2 < 0.05f);  /* y queda pegado al objetivo parado */

    /* 4. no intrusión: el gemelo físico sin hooks es idéntico */
    CHECK(GP_WorldStateEquals(w, wt));

    GH_Shutdown();
    GP_WorldFree(w);
    GP_WorldFree(wt);
    printf("\nfisica (hooks∩gphys): %d pasan, %d fallan\n", g_total - g_fallan,
           g_fallan);
    return g_fallan ? 1 : 0;
}

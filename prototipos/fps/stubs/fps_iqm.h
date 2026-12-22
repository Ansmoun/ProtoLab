/* fps_iqm.h — actores y armas IQM con esqueleto (raylib nativo)
 *
 * Assets vendrados de Red Eclipse (CC-BY-SA 4.0, ver
 * assets/re/LICENSE-CC-BY-SA.txt): 7 actores + 7 armas + granada.
 * El formato IQM v2 de Red Eclipse (src/engine/iqm.h de su motor) es el que
 * raylib 5+/6 carga de serie: LoadModel para la malla y LoadModelAnimations
 * para los .iqm de animación (archivos con num_joints=0 y num_poses=N,
 * soportado: rmodels.c usa boneCount=num_poses).
 *
 * El horneado CPU-side (vértices a espacio-mundo + DrawMesh con matriz
 * identidad) replica el patrón del viewmodel AK de demo_fps.c: el backend
 * software RLSW ignora matrices por-draw, y con raylib real ambos caminos
 * son correctos.
 */
#ifndef FPS_IQM_H
#define FPS_IQM_H

#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#define FPS_IQM_MAX_ANIMS 6

typedef struct {
    Model modelo;
    ModelAnimation anims[FPS_IQM_MAX_ANIMS];
    int nanims;
    Mesh *trabajo;          /* mallas horneadas por-draw (espacio-mundo) */
    float escala;           /* alto_objetivo / alto_bb */
    float y_fix;            /* planta los pies en pos.y */
    float y_centro;         /* centra el modelo en pos (viewmodel/granada) */
    bool ok;
} FpsIqm;

/* alto_objetivo > 0: normaliza la altura del modelo (las mallas RE vienen
 * en unidades inconsistentes: el soldado mide 15 u, la sentría 1.5 u) */
static bool fps_iqm_cargar(FpsIqm *a, const char *mesh, const char *textura,
                           const char *const *anims, int nanims,
                           float alto_objetivo)
{
    memset(a, 0, sizeof *a);
    a->modelo = LoadModel(mesh);
    if (a->modelo.meshCount <= 0) {
        a->ok = false;
        return false;
    }
    if (textura && FileExists(textura)) {
        Texture2D tex = LoadTexture(textura);
        for (int i = 0; i < a->modelo.materialCount; i++)
            a->modelo.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture = tex;
    }
    if (nanims > FPS_IQM_MAX_ANIMS) nanims = FPS_IQM_MAX_ANIMS;
    for (int i = 0; i < nanims; i++) {
        int n = 0;
        ModelAnimation *vec = LoadModelAnimations(anims[i], &n);
        if (n > 0) a->anims[a->nanims++] = vec[0];
        for (int k = 1; k < n; k++)
            UnloadModelAnimations(&vec[k], 1);
        free(vec);
    }
    BoundingBox bb = GetModelBoundingBox(a->modelo);
    float alto = bb.max.y - bb.min.y;
    if (alto < 0.01f) alto = 1.0f;
    a->escala = alto_objetivo > 0.0f ? alto_objetivo / alto : 1.0f;
    a->y_fix = -bb.min.y * a->escala;
    a->y_centro = -(bb.min.y + bb.max.y) * 0.5f * a->escala;
    a->trabajo = calloc((size_t)a->modelo.meshCount, sizeof(Mesh));
    for (int i = 0; i < a->modelo.meshCount; i++) {
        const Mesh *ms = &a->modelo.meshes[i];
        Mesh *wk = &a->trabajo[i];
        *wk = *ms;          /* hereda counts/pointers; solo vertices propios */
        wk->vertices = malloc(sizeof(float) * (size_t)ms->vertexCount * 3);
    }
    a->ok = true;
    return true;
}

static void fps_iqm_descargar(FpsIqm *a)
{
    if (!a->ok) return;
    if (a->trabajo) {
        for (int i = 0; i < a->modelo.meshCount; i++)
            free(a->trabajo[i].vertices);
        free(a->trabajo);
    }
    for (int i = 0; i < a->nanims; i++)
        UnloadModelAnimations(&a->anims[i], 1);
    UnloadModel(a->modelo);
    a->ok = false;
}

/* dibuja el actor; anim<0 = pose de bind (sin animar).
 * clock/dt avanzan la animación local del actor.
 * rot = rotY(yaw + yaw_extra) · rotX(pitch) · escala(a->escala * mult)
 * anclar_pies: pos es el punto de los pies; si no, pos es el centro. */
static void fps_iqm_dibujar(FpsIqm *a, int anim, float *clock, float dt,
                            Vector3 pos, float yaw, float pitch,
                            float yaw_extra, float mult, bool anclar_pies)
{
    if (!a->ok) return;
    if (anim >= 0 && anim < a->nanims) {
        ModelAnimation *an = &a->anims[anim];
        if (an->keyframeCount > 0) {
            *clock += dt * 24.0f;       /* RE anima ~24 fps */
            int frame = (int)fmodf(*clock, (float)an->keyframeCount);
            UpdateModelAnimation(a->modelo, *an, frame);
        }
    }
    float e = a->escala * mult;
    Vector3 p = { pos.x, pos.y + (anclar_pies ? a->y_fix : a->y_centro) * mult,
                  pos.z };
    Matrix rot = MatrixMultiply(MatrixMultiply(
                                    MatrixRotateY(yaw + yaw_extra),
                                    MatrixRotateX(pitch)),
                                MatrixScale(e, e, e));
    for (int i = 0; i < a->modelo.meshCount; i++) {
        const Mesh *fr = &a->modelo.meshes[i];
        Mesh *wk = &a->trabajo[i];
        for (int v = 0; v < fr->vertexCount; v++) {
            Vector3 pv = { fr->vertices[v * 3 + 0], fr->vertices[v * 3 + 1],
                           fr->vertices[v * 3 + 2] };
            Vector3 wv = Vector3Add(Vector3Transform(pv, rot), p);
            wk->vertices[v * 3 + 0] = wv.x;
            wk->vertices[v * 3 + 1] = wv.y;
            wk->vertices[v * 3 + 2] = wv.z;
        }
        DrawMesh(*wk, a->modelo.materials[a->modelo.meshMaterial
                                            ? a->modelo.meshMaterial[i] : 0],
                 MatrixIdentity());
    }
}

#endif /* FPS_IQM_H */

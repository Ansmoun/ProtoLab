/* gvfx_core.c — núcleo de efectos como datos (F0). Ver docs/DESIGN.md.
 * Claves:
 *   - edad por efecto, fade derivado EN LA VISTA (1-edad/ttl, flash ^2)
 *   - GV_Tick compacta ESTABLE: los supervivientes conservan orden de
 *     inserción (los ids internos vivos nunca cambian — lección textures)
 *   - trail = anillo FIFO de puntos con edad propia; la vista lo emite
 *     del más viejo al más nuevo
 *   - cero malloc, cero reloj, cero azar: la misma secuencia de llamadas
 *     produce vistas BIT A BIT idénticas (H2)
 */
#include "gvfx.h"

#include <string.h>

#ifndef GVFX_DISABLED

int GV_Init(GVFx* fx)
{
    if (!fx) return -1;
    memset(fx, 0, sizeof *fx);
    return 0;
}

void GV_Clear(GVFx* fx)
{
    if (!fx) return;
    uint32_t nextId = fx->nextId;
    uint32_t dh = fx->decalHighWater, fh = fx->flashHighWater;
    uint32_t th = fx->trailHighWater;
    memset(fx, 0, sizeof *fx);
    fx->nextId = nextId; /* Clear NO rebobina ids (estables por sesión) */
    fx->decalHighWater = dh;
    fx->flashHighWater = fh;
    fx->trailHighWater = th;
}

static bool vec3_ok(const float v[3])
{
    return v && v[0] == v[0] && v[1] == v[1] && v[2] == v[2];
}

int GV_Decal(GVFx* fx, const float pos[3], const float normal[3], float size,
             GVColor color, float ttl)
{
    if (!fx || !vec3_ok(pos) || !vec3_ok(normal) || !(size > 0.f) ||
        !(ttl > 0.f))
        return -1;
    if (fx->nDecals >= GV_MAX_DECALS) return -1;
    GVDecal* d = &fx->decals[fx->nDecals++];
    if (fx->nDecals > fx->decalHighWater) fx->decalHighWater = fx->nDecals;
    memcpy(d->pos, pos, sizeof d->pos);
    memcpy(d->normal, normal, sizeof d->normal);
    d->size = size;
    d->color = color;
    d->ttl = ttl;
    d->age = 0.f;
    return 0;
}

int GV_Flash(GVFx* fx, const float pos[3], float radius, GVColor color,
             float ttl)
{
    if (!fx || !vec3_ok(pos) || !(radius > 0.f) || !(ttl > 0.f)) return -1;
    if (fx->nFlashes >= GV_MAX_FLASHES) return -1;
    GVFlash* f = &fx->flashes[fx->nFlashes++];
    if (fx->nFlashes > fx->flashHighWater) fx->flashHighWater = fx->nFlashes;
    memcpy(f->pos, pos, sizeof f->pos);
    f->radius = radius;
    f->color = color;
    f->ttl = ttl;
    f->age = 0.f;
    return 0;
}

int GV_TrailPoint(GVFx* fx, uint32_t id, const float pos[3], float ttl)
{
    if (!fx || !vec3_ok(pos) || !(ttl > 0.f)) return -1;
    GVTrail* tr = NULL;
    for (uint32_t i = 0; i < fx->nTrails; i++) {
        if (fx->trails[i].id == id) {
            tr = &fx->trails[i];
            break;
        }
    }
    if (!tr) {
        if (fx->nTrails >= GV_MAX_TRAILS) return -1;
        tr = &fx->trails[fx->nTrails++];
        if (fx->nTrails > fx->trailHighWater) fx->trailHighWater = fx->nTrails;
        memset(tr, 0, sizeof *tr);
        tr->id = id;
    }
    uint32_t w = (tr->head + tr->nPts) % GV_TRAIL_POINTS;
    if (tr->nPts < GV_TRAIL_POINTS) {
        tr->nPts++;
    } else { /* anillo lleno: el más viejo muere, head avanza */
        tr->head = (tr->head + 1) % GV_TRAIL_POINTS;
    }
    memcpy(tr->pts[w], pos, sizeof tr->pts[w]);
    tr->ages[w] = 0.f;
    tr->ttls[w] = ttl;
    return 0;
}

int GV_Tick(GVFx* fx, float dt)
{
    if (!fx || dt < 0.f) return -1;

    /* decals: envejecer y compactar estable en una pasada */
    uint32_t w = 0;
    for (uint32_t i = 0; i < fx->nDecals; i++) {
        GVDecal* d = &fx->decals[i];
        d->age += dt;
        if (d->age < d->ttl) {
            if (w != i) fx->decals[w] = *d;
            w++;
        }
    }
    fx->nDecals = w;

    w = 0;
    for (uint32_t i = 0; i < fx->nFlashes; i++) {
        GVFlash* f = &fx->flashes[i];
        f->age += dt;
        if (f->age < f->ttl) {
            if (w != i) fx->flashes[w] = *f;
            w++;
        }
    }
    fx->nFlashes = w;

    /* trails: envejece puntos, expira el trail sin puntos vivos */
    w = 0;
    for (uint32_t i = 0; i < fx->nTrails; i++) {
        GVTrail* tr = &fx->trails[i];
        /* descartar del frente los puntos expirados (el anillo está
         * ordenado del más viejo al más nuevo en edad RELATIVA) */
        while (tr->nPts > 0) {
            float* a = &tr->ages[tr->head];
            *a += dt;
            if (*a < tr->ttls[tr->head]) break;
            tr->head = (tr->head + 1) % GV_TRAIL_POINTS;
            tr->nPts--;
        }
        /* envejecer el resto */
        for (uint32_t k = 1; k < tr->nPts; k++) {
            uint32_t idx = (tr->head + k) % GV_TRAIL_POINTS;
            tr->ages[idx] += dt;
        }
        if (tr->nPts > 0) {
            if (w != i) fx->trails[w] = *tr;
            w++;
        }
    }
    fx->nTrails = w;
    return 0;
}

static float fade_of(float age, float ttl)
{
    float f = 1.f - age / ttl;
    return f < 0.f ? 0.f : f;
}

void GV_View(const GVFx* fx, GVView* out)
{
    if (!out) return;
    memset(out, 0, sizeof *out);
    if (!fx) return;
    out->nDecals = fx->nDecals;
    for (uint32_t i = 0; i < fx->nDecals; i++) {
        GVDecalView* v = &out->decals[i];
        const GVDecal* d = &fx->decals[i];
        memcpy(v->pos, d->pos, sizeof v->pos);
        memcpy(v->normal, d->normal, sizeof v->normal);
        v->size = d->size;
        v->color = d->color;
        v->alpha = fade_of(d->age, d->ttl);
    }
    out->nFlashes = fx->nFlashes;
    for (uint32_t i = 0; i < fx->nFlashes; i++) {
        GVFlashView* v = &out->flashes[i];
        const GVFlash* f = &fx->flashes[i];
        memcpy(v->pos, f->pos, sizeof v->pos);
        v->radius = f->radius;
        v->color = f->color;
        float a = fade_of(f->age, f->ttl);
        v->intensity = a * a;
    }
    out->nTrails = fx->nTrails;
    for (uint32_t i = 0; i < fx->nTrails; i++) {
        GVTrailView* v = &out->trails[i];
        const GVTrail* tr = &fx->trails[i];
        v->id = tr->id;
        v->nPts = tr->nPts;
        for (uint32_t k = 0; k < tr->nPts; k++) {
            uint32_t idx = (tr->head + k) % GV_TRAIL_POINTS;
            memcpy(v->pts[k], tr->pts[idx], sizeof v->pts[k]);
            v->alphas[k] = fade_of(tr->ages[idx], tr->ttls[idx]);
        }
    }
}

#else /* GVFX_DISABLED: stubs de la casa */

int GV_Init(GVFx* fx) { (void)fx; return -1; }
void GV_Clear(GVFx* fx) { (void)fx; }
int GV_Decal(GVFx* fx, const float p[3], const float n[3], float s,
             GVColor c, float t)
{ (void)fx; (void)p; (void)n; (void)s; (void)c; (void)t; return -1; }
int GV_Flash(GVFx* fx, const float p[3], float r, GVColor c, float t)
{ (void)fx; (void)p; (void)r; (void)c; (void)t; return -1; }
int GV_TrailPoint(GVFx* fx, uint32_t id, const float p[3], float t)
{ (void)fx; (void)id; (void)p; (void)t; return -1; }
int GV_Tick(GVFx* fx, float dt) { (void)fx; (void)dt; return -1; }
void GV_View(const GVFx* fx, GVView* out)
{ (void)fx; if (out) memset(out, 0, sizeof *out); }

#endif /* GVFX_DISABLED */

/* gstream_core — núcleo del módulo 6. Ver docs/MOTOR.md: secciones AABB,
 * frustum culling por 6 planos (test p-vertex), LOD por umbrales de
 * distancia, cola de carga presupuestada con histéresis. Sin malloc por
 * tick, determinista (mismo orden de inserción = mismas listas). */
#include "gstream.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <stdlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    float nx, ny, nz, d; /* plano: n·p + d >= 0 = dentro */
} Plane;

struct GSTWorld {
    GSTConfig cfg;
    GSTSectionDesc* desc;
    GSTSection* sec;
    uint32_t count, cap;
    uint32_t nextId;
    /* resultados del tick */
    uint32_t* vis;
    uint32_t visCount;
    uint32_t* justLoaded;
    uint32_t jlCount;
    uint32_t* justUnloaded;
    uint32_t juCount;
    /* cola de carga: índices */
    uint32_t* queue;
    uint32_t qHead, qCount;
    Plane planes[6];
    float cx, cy, cz; /* cámara del último tick */
};

GSTWorld* GST_New(const GSTConfig* cfg) {
    GSTWorld* w = calloc(1, sizeof(GSTWorld));
    if (!w) return NULL;
    w->cfg.maxSections = cfg && cfg->maxSections ? cfg->maxSections : 512;
    w->cfg.loadBudget = cfg && cfg->loadBudget ? cfg->loadBudget : 2;
    w->cfg.loadDist = cfg && cfg->loadDist > 0 ? cfg->loadDist : 80.0f;
    w->cfg.unloadDist =
        cfg && cfg->unloadDist > 0 ? cfg->unloadDist : 100.0f;
    if (w->cfg.unloadDist < w->cfg.loadDist) w->cfg.unloadDist = w->cfg.loadDist;
    w->cap = w->cfg.maxSections;
    w->desc = calloc(w->cap, sizeof(GSTSectionDesc));
    w->sec = calloc(w->cap, sizeof(GSTSection));
    w->vis = calloc(w->cap, sizeof(uint32_t));
    w->justLoaded = calloc(w->cap, sizeof(uint32_t));
    w->justUnloaded = calloc(w->cap, sizeof(uint32_t));
    w->queue = calloc(w->cap, sizeof(uint32_t));
    if (!w->desc || !w->sec || !w->vis || !w->justLoaded || !w->justUnloaded ||
        !w->queue) {
        free(w->desc);
        free(w->sec);
        free(w->vis);
        free(w->justLoaded);
        free(w->justUnloaded);
        free(w->queue);
        free(w);
        return NULL;
    }
    w->nextId = 1;
    return w;
}

void GST_Free(GSTWorld* w) {
    if (!w) return;
    free(w->desc);
    free(w->sec);
    free(w->vis);
    free(w->justLoaded);
    free(w->justUnloaded);
    free(w->queue);
    free(w);
}

GSTSection* GST_AddSection(GSTWorld* w, const GSTSectionDesc* d) {
    if (!w || !d || w->count >= w->cap) return NULL;
    if (d->minx >= d->maxx || d->miny >= d->maxy || d->minz >= d->maxz)
        return NULL; /* sin volumen no hay sección */
    uint32_t i = w->count++;
    w->desc[i] = *d;
    if (w->desc[i].lodCount == 0 || w->desc[i].lodCount > GST_MAX_LODS)
        w->desc[i].lodCount = 1;
    GSTSection* s = &w->sec[i];
    memset(s, 0, sizeof *s);
    s->id = w->nextId++;
    s->instances = d->instances;
    return s;
}

void GST_RemoveSection(GSTWorld* w, GSTSection* s) {
    if (!w || !s || s < w->sec || s >= w->sec + w->count) return;
    uint32_t i = (uint32_t)(s - w->sec);
    w->desc[i] = w->desc[w->count - 1];
    w->sec[i] = w->sec[w->count - 1];
    w->count--;
    /* los índices de resultados vivían del tick anterior: se invalidan */
    w->visCount = w->jlCount = w->juCount = 0;
    w->qHead = w->qCount = 0;
}

uint32_t GST_SectionCount(const GSTWorld* w) { return w ? w->count : 0; }

GSTSection* GST_SectionAt(GSTWorld* w, uint32_t i) {
    return w && i < w->count ? &w->sec[i] : NULL;
}

float GST_SectionDist(const GSTWorld* w, const GSTSection* s) {
    if (!w || !s || s < w->sec || s >= w->sec + w->count) return -1.0f;
    const GSTSectionDesc* d = &w->desc[s - w->sec];
    float x = w->cx < d->minx ? d->minx : (w->cx > d->maxx ? d->maxx : w->cx);
    float y = w->cy < d->miny ? d->miny : (w->cy > d->maxy ? d->maxy : w->cy);
    float z = w->cz < d->minz ? d->minz : (w->cz > d->maxz ? d->maxz : w->cz);
    float dx = w->cx - x, dy = w->cy - y, dz = w->cz - z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

/* ---------------- frustum ----------------------------------------------------- */

static void build_frustum(GSTWorld* w, const GSTCamera* c) {
    float fx = c->fx, fy = c->fy, fz = c->fz;
    float len = sqrtf(fx * fx + fy * fy + fz * fz);
    if (len < 1e-9f) {
        fx = 0;
        fy = 0;
        fz = 1;
        len = 1;
    }
    fx /= len;
    fy /= len;
    fz /= len;
    float fov = c->fovYDeg > 0 ? c->fovYDeg : 60.0f;
    float aspect = c->aspect > 0 ? c->aspect : 16.0f / 9.0f;
    float nz = c->nearZ > 0 ? c->nearZ : 0.1f;
    float fzFar = c->farZ > 0 ? c->farZ : 500.0f;
    float th = tanf(fov * 0.5f * (float)M_PI / 180.0f);
    float sh = th;              /* half-height en el plano z=1 */
    float sw = th * aspect;     /* half-width */

    /* base ortonormal: right, up */
    float rx, ry, rz;
    /* right = forward × up(0,1,0) normalizado; si forward ~ Y, usar X */
    if (fabsf(fy) > 0.999f) {
        rx = 1;
        ry = 0;
        rz = 0;
    } else {
        rx = fz;
        ry = 0;
        rz = -fx;
        float rl = sqrtf(rx * rx + rz * rz);
        rx /= rl;
        rz /= rl;
    }
    /* up = right × forward */
    float ux = ry * fz - rz * fy;
    float uy = rz * fx - rx * fz;
    float uz = rx * fy - ry * fx;

    /* planos laterales: cada plano contiene el eje vertical/horizontal del
     * frustum y el canto correspondiente; su normal es right/up combinados
     * con f (NO la dirección del canto, que es lo que va DENTRO del plano) */
    Plane* p = w->planes;
    /* near / far */
    p[0] = (Plane){fx, fy, fz, -(fx * c->px + fy * c->py + fz * c->pz + nz)};
    p[1] = (Plane){-fx, -fy, -fz,
                   (fx * c->px + fy * c->py + fz * c->pz) + fzFar};
    float kx, ky, kz, inv;
    /* lado -right: n = right + sw*f */
    kx = rx + sw * fx;
    ky = ry + sw * fy;
    kz = rz + sw * fz;
    inv = 1.0f / sqrtf(kx * kx + ky * ky + kz * kz);
    p[2] = (Plane){kx * inv, ky * inv, kz * inv,
                   -(kx * c->px + ky * c->py + kz * c->pz) * inv};
    /* lado +right: n = sw*f - right */
    kx = sw * fx - rx;
    ky = sw * fy - ry;
    kz = sw * fz - rz;
    inv = 1.0f / sqrtf(kx * kx + ky * ky + kz * kz);
    p[3] = (Plane){kx * inv, ky * inv, kz * inv,
                   -(kx * c->px + ky * c->py + kz * c->pz) * inv};
    /* lado -up: n = up + sh*f */
    kx = ux + sh * fx;
    ky = uy + sh * fy;
    kz = uz + sh * fz;
    inv = 1.0f / sqrtf(kx * kx + ky * ky + kz * kz);
    p[4] = (Plane){kx * inv, ky * inv, kz * inv,
                   -(kx * c->px + ky * c->py + kz * c->pz) * inv};
    /* lado +up: n = sh*f - up */
    kx = sh * fx - ux;
    ky = sh * fy - uy;
    kz = sh * fz - uz;
    inv = 1.0f / sqrtf(kx * kx + ky * ky + kz * kz);
    p[5] = (Plane){kx * inv, ky * inv, kz * inv,
                   -(kx * c->px + ky * c->py + kz * c->pz) * inv};
}

static bool aabb_in_frustum(const GSTWorld* w, const GSTSectionDesc* d) {
    for (int i = 0; i < 6; i++) {
        const Plane* pl = &w->planes[i];
        /* p-vertex: la esquina MÁS hacia el plano */
        float px = pl->nx >= 0 ? d->maxx : d->minx;
        float py = pl->ny >= 0 ? d->maxy : d->miny;
        float pz = pl->nz >= 0 ? d->maxz : d->minz;
        if (pl->nx * px + pl->ny * py + pl->nz * pz + pl->d < 0) return false;
    }
    return true;
}

/* ---------------- tick --------------------------------------------------------- */

void GST_Tick(GSTWorld* w, const GSTCamera* cam) {
    if (!w || !cam) return;
    w->cx = cam->px;
    w->cy = cam->py;
    w->cz = cam->pz;
    build_frustum(w, cam);
    w->visCount = 0;
    w->jlCount = 0;
    w->juCount = 0;

    for (uint32_t i = 0; i < w->count; i++) {
        GSTSection* s = &w->sec[i];
        const GSTSectionDesc* d = &w->desc[i];
        s->visible = false;
        float dist = GST_SectionDist(w, s);

        if (!s->loaded && !s->queued && dist <= w->cfg.loadDist) {
            s->queued = true;
            w->queue[(w->qHead + w->qCount) % w->cap] = i;
            w->qCount++;
        }
        if (s->queued && dist > w->cfg.unloadDist) {
            /* se alejó antes de cargar: fuera de la cola */
            s->queued = false;
        }
        if (s->loaded && dist > w->cfg.unloadDist) {
            s->loaded = false;
            w->justUnloaded[w->juCount++] = i;
        }
        if (s->loaded && aabb_in_frustum(w, d)) {
            s->visible = true;
            w->vis[w->visCount++] = i;
            /* LOD por distancia: escalón más alto cuya distancia de cambio
             * ya se superó */
            s->lod = 0;
            for (uint32_t l = 0; l + 1 < d->lodCount; l++)
                if (dist >= d->lods[l]) s->lod = l + 1;
        }
    }

    /* presupuesto de carga: N por tick, en orden de cola (FIFO) */
    uint32_t budget = w->cfg.loadBudget;
    uint32_t procesados = 0;
    while (w->qCount > 0 && budget > 0 && procesados < w->cap) {
        uint32_t i = w->queue[w->qHead];
        w->qHead = (w->qHead + 1) % w->cap;
        w->qCount--;
        procesados++;
        if (!w->sec[i].queued) continue; /* se canceló en la cola */
        w->sec[i].queued = false;
        w->sec[i].loaded = true;
        w->justLoaded[w->jlCount++] = i;
        budget--;
    }
}

/* ---------------- resultados ----------------------------------------------------- */

uint32_t GST_VisibleCount(const GSTWorld* w) { return w ? w->visCount : 0; }

const GSTSection* GST_VisibleAt(const GSTWorld* w, uint32_t i) {
    return w && i < w->visCount ? &w->sec[w->vis[i]] : NULL;
}

uint32_t GST_LoadedCount(const GSTWorld* w) {
    if (!w) return 0;
    uint32_t n = 0;
    for (uint32_t i = 0; i < w->count; i++)
        if (w->sec[i].loaded) n++;
    return n;
}

uint32_t GST_JustLoadedCount(const GSTWorld* w) { return w ? w->jlCount : 0; }

const GSTSection* GST_JustLoadedAt(const GSTWorld* w, uint32_t i) {
    return w && i < w->jlCount ? &w->sec[w->justLoaded[i]] : NULL;
}

uint32_t GST_JustUnloadedCount(const GSTWorld* w) { return w ? w->juCount : 0; }

const GSTSection* GST_JustUnloadedAt(const GSTWorld* w, uint32_t i) {
    return w && i < w->juCount ? &w->sec[w->justUnloaded[i]] : NULL;
}

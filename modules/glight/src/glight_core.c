/* glight_core.c — núcleo de datos de glight (sin GPU, sin malloc tras Init).
 *
 * Semántica fotométrica (docs/REFERENCES.md, filament F2):
 * - direccional: irradiancia constante = lux (sin caída).
 * - point: E = candela * w(d) / (d² + eps), w(d) = max(0, 1-(d/r)²)
 *   (ventanado: E(r) = 0 exacto; epsilon: nunca divide por 0).
 * - spot: E de point × falloff de cono en coseno:
 *   t = clamp((cos - cosOuter) / (cosInner - cosOuter), 0, 1);
 *   cosInner == cosOuter ⇒ escalón exacto en el cono.
 * Solo +, *, /: float IEEE-754 determinista, sin trascendentes.
 */
#include "glight.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define GLT_EPS 1e-4f

static GLLight  g_lights[GLT_MAX_LIGHTS];
static int      g_count = 0;
static GLTStats g_stats;
static char     g_err[128];
static int      g_inited = 0;

static void set_err(const char *msg)
{
    snprintf(g_err, sizeof g_err, "%s", msg);
}

int GLT_Init(void)
{
    memset(g_lights, 0, sizeof g_lights);
    memset(&g_stats, 0, sizeof g_stats);
    g_count = 0;
    g_err[0] = '\0';
    g_inited = 1;
    return 0;
}

void GLT_Shutdown(void)
{
    g_count = 0;
    g_inited = 0;
}

/* valida y normaliza IN SITU una copia de la luz; 0 ok, -1 arg */
static int validate(GLLight *l)
{
    if (!l) { set_err("luz nula"); return -1; }
    if (l->type < GLT_DIRECTIONAL || l->type > GLT_SPOT) {
        set_err("tipo de luz inválido");
        return -1;
    }
    if (l->lux < 0.0f || l->candela < 0.0f) {
        set_err("intensidad negativa");
        return -1;
    }
    if (l->type == GLT_POINT || l->type == GLT_SPOT) {
        if (!(l->radius > 0.0f)) { set_err("radio <= 0"); return -1; }
    }
    if (l->type == GLT_DIRECTIONAL || l->type == GLT_SPOT) {
        float len = sqrtf(l->dx * l->dx + l->dy * l->dy + l->dz * l->dz);
        if (len < 1e-6f) { set_err("dirección nula"); return -1; }
        l->dx /= len; l->dy /= len; l->dz /= len;
    }
    if (l->type == GLT_SPOT) {
        if (l->cosOuter < -1.0f || l->cosOuter > 1.0f
            || l->cosInner < -1.0f || l->cosInner > 1.0f
            || l->cosOuter > l->cosInner) {
            set_err("cono spot inválido (outer > inner o fuera de [-1,1])");
            return -1;
        }
    }
    return 0;
}

int GLT_Add(const GLLight *l)
{
    if (!g_inited) { set_err("no inicializado"); return -1; }
    if (g_count >= GLT_MAX_LIGHTS) { set_err("8 luces ocupadas"); return -1; }
    if (!l) { set_err("luz nula"); return -1; }
    GLLight c = *l;
    if (validate(&c) != 0) return -1;
    g_lights[g_count] = c;
    g_stats.live = (uint32_t)(g_count + 1);
    g_stats.addedTotal++;
    return g_count++;
}

int GLT_Count(void) { return g_count; }

const GLLight *GLT_Get(int id)
{
    if (id < 0 || id >= g_count) return NULL;
    return &g_lights[id];
}

int GLT_Set(int id, const GLLight *l)
{
    if (id < 0 || id >= g_count) { set_err("id inválido"); return GLT_ERR_ARG; }
    if (!l) { set_err("luz nula"); return GLT_ERR_ARG; }
    GLLight c = *l;
    if (validate(&c) != 0) return GLT_ERR_ARG;
    g_lights[id] = c;
    return GLT_OK;
}

void GLT_Remove(int id)
{
    if (id < 0 || id >= g_count) return;
    g_lights[id] = g_lights[g_count - 1];   /* swap-with-last */
    g_count--;
    g_stats.live = (uint32_t)g_count;
    g_stats.removedTotal++;
}

/* irradiancia de UNA luz ya validada sobre un punto */
static float evaluar(const GLLight *l, float x, float y, float z)
{
    if (l->type == GLT_DIRECTIONAL)
        return l->lux;

    float dxp = x - l->x, dyp = y - l->y, dzp = z - l->z;
    float d2 = dxp * dxp + dyp * dyp + dzp * dzp;
    float d = sqrtf(d2);
    if (d >= l->radius) return 0.0f;         /* ventanado: muere en r */

    float w = 1.0f - (d2 / (l->radius * l->radius));
    if (w < 0.0f) w = 0.0f;
    float e = l->candela * w / (d2 + GLT_EPS);

    if (l->type == GLT_SPOT && d > 0.0f) {
        float inv = 1.0f / d;
        float cosp = (dxp * l->dx + dyp * l->dy + dzp * l->dz) * inv;
        if (cosp <= l->cosOuter) return 0.0f;
        float den = l->cosInner - l->cosOuter;
        float t = (den > 0.0f) ? (cosp - l->cosOuter) / den : 1.0f;
        if (t > 1.0f) t = 1.0f;
        e *= t;
    }
    return e;
}

float GLT_Eval(int id, float x, float y, float z)
{
    if (id < 0 || id >= g_count) return 0.0f;
    g_stats.evalsTotal++;
    return evaluar(&g_lights[id], x, y, z);
}

int GLT_EvalAll(float x, float y, float z, float *out, int cap)
{
    if (!out || cap <= 0) return 0;
    int n = g_count < cap ? g_count : cap;
    for (int i = 0; i < n; i++)
        out[i] = evaluar(&g_lights[i], x, y, z);
    g_stats.evalsTotal += (uint64_t)n;
    return n;
}

const GLTStats *GLT_Stats(void)
{
    if (!g_inited) return NULL;
    return &g_stats;
}

const char *GLT_GetError(void)
{
    return g_err;
}

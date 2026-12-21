#include "gscene.h"

#include <math.h>
#include <string.h>

#define GSC_ID_INDEX(id) (((id) & 0xffffu) - 1u)
#define GSC_ID_GEN(id) ((id) >> 16)
#define GSC_ID_MAKE(gen, index) (((gen) << 16) | ((index) + 1u))
#define GSC_KNOWN_FLAGS (GSC_NODE_VISIBLE | GSC_NODE_FOCUSABLE | GSC_NODE_CLIPPING | GSC_NODE_DRAGGABLE)

static GSCResult gsc_fail(GSCWorld* w, GSCResult err)
{
    if (w) w->last_error = err;
    return err;
}

static uint32_t gsc_next_generation(uint32_t generation)
{
    generation++;
    if (generation == 0 || generation > 65535u) generation = 1;
    return generation;
}

static uint32_t gsc_next_revision(uint32_t revision)
{
    revision++;
    if (revision == 0) revision = 1;
    return revision;
}

static GSCNode* gsc_node(GSCWorld* w, GSCNodeId id)
{
    uint32_t index;
    GSCNode* n;
    if (!w || id == GSC_INVALID_NODE) return NULL;
    index = GSC_ID_INDEX(id);
    if (index >= w->max_nodes || index >= GSC_MAX_NODES) return NULL;
    n = &w->nodes[index];
    if (!n->used || n->generation != GSC_ID_GEN(id)) return NULL;
    return n;
}

static const GSCNode* gsc_node_const(const GSCWorld* w, GSCNodeId id)
{
    return gsc_node((GSCWorld*)w, id);
}

static GSCTrack* gsc_track(GSCWorld* w, GSCTrackId id)
{
    uint32_t index;
    GSCTrack* t;
    if (!w || id == GSC_INVALID_TRACK) return NULL;
    index = GSC_ID_INDEX(id);
    if (index >= w->max_tracks || index >= GSC_MAX_TRACKS) return NULL;
    t = &w->tracks[index];
    if (!t->used || t->generation != GSC_ID_GEN(id)) return NULL;
    return t;
}

static const GSCTrack* gsc_track_const(const GSCWorld* w, GSCTrackId id)
{
    return gsc_track((GSCWorld*)w, id);
}

static GSCTransition* gsc_transition(GSCWorld* w, GSCTransitionId id)
{
    uint32_t index;
    GSCTransition* t;
    if (!w || id == GSC_INVALID_TRANSITION) return NULL;
    index = GSC_ID_INDEX(id);
    if (index >= w->max_transitions || index >= GSC_MAX_TRANSITIONS) return NULL;
    t = &w->transitions[index];
    if (!t->used || t->generation != GSC_ID_GEN(id)) return NULL;
    return t;
}

static const GSCTransition* gsc_transition_const(const GSCWorld* w, GSCTransitionId id)
{
    return gsc_transition((GSCWorld*)w, id);
}

static bool gsc_finite_float(float v)
{
    return isfinite((double)v) != 0;
}

static bool gsc_finite_double(double v)
{
    return isfinite(v) != 0;
}

static bool gsc_transform_valid(GSCTransform* t)
{
    GM_Quat q;
    if (!t) return false;
    if (!gsc_finite_float(t->pos.x) || !gsc_finite_float(t->pos.y) ||
        !gsc_finite_float(t->pos.z) || !gsc_finite_float(t->scale.x) ||
        !gsc_finite_float(t->scale.y) || !gsc_finite_float(t->scale.z) ||
        !gsc_finite_float(t->rot.x) || !gsc_finite_float(t->rot.y) ||
        !gsc_finite_float(t->rot.z) || !gsc_finite_float(t->rot.w)) return false;
    if (t->scale.x == 0.0f && t->scale.y == 0.0f && t->scale.z == 0.0f) {
        t->scale = (GM_Vec3){1.0f, 1.0f, 1.0f};
    } else if (t->scale.x == 0.0f || t->scale.y == 0.0f || t->scale.z == 0.0f) {
        return false;
    }
    q = t->rot;
    if (q.x == 0.0f && q.y == 0.0f && q.z == 0.0f && q.w == 0.0f) {
        q = GM_QuatIdentity();
    } else {
        GM_Quat normalized;
        if (!GM_QuatNorm(&q, &normalized)) return false;
        q = normalized;
    }
    t->rot = q;
    return true;
}

static bool gsc_transform_equal(const GSCTransform* a, const GSCTransform* b)
{
    return a->pos.x == b->pos.x && a->pos.y == b->pos.y && a->pos.z == b->pos.z &&
           a->rot.x == b->rot.x && a->rot.y == b->rot.y && a->rot.z == b->rot.z &&
           a->rot.w == b->rot.w && a->scale.x == b->scale.x &&
           a->scale.y == b->scale.y && a->scale.z == b->scale.z;
}

GSCTransform GSC_IdentityTransform(void)
{
    GSCTransform t;
    t.pos = (GM_Vec3){0.0f, 0.0f, 0.0f};
    t.rot = GM_QuatIdentity();
    t.scale = (GM_Vec3){1.0f, 1.0f, 1.0f};
    return t;
}

GSCTransform GSC_Transform2D(float x, float y, float rot_z, float scale_xy)
{
    GSCTransform t = GSC_IdentityTransform();
    t.pos.x = x;
    t.pos.y = y;
    t.rot = GM_QuatFromAxisAngle((GM_Vec3){0.0f, 0.0f, 1.0f}, rot_z);
    t.scale.x = scale_xy;
    t.scale.y = scale_xy;
    return t;
}

GSCResult GSC_Init(GSCWorld* w, const GSCConfig* cfg)
{
    GSCConfig c;
    if (!w) return GSC_ERR_ARG;
    if (cfg) c = *cfg;
    else memset(&c, 0, sizeof c);
    if (c.max_nodes > GSC_MAX_NODES || c.max_tracks > GSC_MAX_TRACKS ||
        c.max_cache > GSC_MAX_CACHE || c.max_transitions > GSC_MAX_TRANSITIONS ||
        !gsc_finite_float(c.gesture_min_component) ||
        !gsc_finite_float(c.gesture_min_stroke) ||
        c.gesture_min_component < 0.0f || c.gesture_min_stroke < 0.0f) {
        return gsc_fail(w, GSC_ERR_ARG);
    }
    memset(w, 0, sizeof *w);
    w->max_nodes = c.max_nodes ? c.max_nodes : GSC_MAX_NODES;
    w->max_tracks = c.max_tracks ? c.max_tracks : GSC_MAX_TRACKS;
    w->max_cache = c.max_cache ? c.max_cache : GSC_MAX_CACHE;
    w->max_transitions = c.max_transitions ? c.max_transitions : GSC_MAX_TRANSITIONS;
    w->gesture_min_component = c.gesture_min_component > 0.0f ? c.gesture_min_component : 24.0f;
    w->gesture_min_stroke = c.gesture_min_stroke > 0.0f ? c.gesture_min_stroke : 48.0f;
    w->gesture_current_direction = GSC_GESTURE_NONE;
    w->last_error = GSC_OK;
    return GSC_OK;
}

void GSC_Shutdown(GSCWorld* w)
{
    if (w) memset(w, 0, sizeof *w);
}

GSCResult GSC_GetError(const GSCWorld* w)
{
    return w ? w->last_error : GSC_ERR_ARG;
}

static void gsc_update_stats(GSCWorld* w)
{
    uint32_t i;
    if (!w) return;
    w->stats.nodes = 0;
    w->stats.tracks = 0;
    w->stats.cache_entries = 0;
    w->stats.dirty_nodes = 0;
    w->stats.transitions = 0;
    for (i = 0; i < w->max_nodes; i++) {
        if (w->nodes[i].used) {
            w->stats.nodes++;
            if (w->nodes[i].dirty) w->stats.dirty_nodes++;
        }
    }
    for (i = 0; i < w->max_tracks; i++) if (w->tracks[i].used) w->stats.tracks++;
    for (i = 0; i < w->max_cache; i++) if (w->cache[i].valid) w->stats.cache_entries++;
    for (i = 0; i < w->max_transitions; i++) if (w->transitions[i].used && w->transitions[i].active) w->stats.transitions++;
}

const GSCStats* GSC_GetStats(const GSCWorld* w)
{
    if (w) gsc_update_stats((GSCWorld*)w);
    return w ? &w->stats : NULL;
}

static bool gsc_name_valid(const GSCWorld* w, const char* name)
{
    size_t n;
    uint32_t i;
    if (!name || !name[0]) return true;
    n = strlen(name);
    if (n > GSC_MAX_NAME) return false;
    for (i = 0; i < w->max_nodes; i++) {
        if (w->nodes[i].used && w->nodes[i].name[0] && strcmp(w->nodes[i].name, name) == 0) return false;
    }
    return true;
}

GSCNodeId GSC_AddNode(GSCWorld* w, const GSCNodeDef* def)
{
    uint32_t i;
    GSCNode* n = NULL;
    GSCTransform local;
    uint32_t flags;
    if (!w || !def) {
        gsc_fail(w, GSC_ERR_ARG);
        return GSC_INVALID_NODE;
    }
    local = def->local;
    if (!gsc_name_valid(w, def->name) || (def->flags & ~GSC_KNOWN_FLAGS) != 0 ||
        (def->parent != GSC_INVALID_NODE && !gsc_node(w, def->parent)) ||
        !gsc_transform_valid(&local)) {
        gsc_fail(w, GSC_ERR_ARG);
        return GSC_INVALID_NODE;
    }
    for (i = 0; i < w->max_nodes; i++) {
        if (!w->nodes[i].used) {
            n = &w->nodes[i];
            break;
        }
    }
    if (!n) {
        gsc_fail(w, GSC_ERR_FULL);
        return GSC_INVALID_NODE;
    }
    flags = def->flags | GSC_NODE_VISIBLE;
    n->generation = gsc_next_generation(n->generation);
    n->used = true;
    n->name[0] = '\0';
    if (def->name) {
        strncpy(n->name, def->name, GSC_MAX_NAME);
        n->name[GSC_MAX_NAME] = '\0';
    }
    n->parent = def->parent;
    n->local = local;
    n->world = local;
    n->local_matrix = GM_Mat4Identity();
    n->world_matrix = GM_Mat4Identity();
    n->inverse_world = GM_Mat4Identity();
    n->bounds = def->bounds;
    if (!gsc_finite_float(n->bounds.x) || !gsc_finite_float(n->bounds.y) ||
        !gsc_finite_float(n->bounds.w) || !gsc_finite_float(n->bounds.h)) {
        n->used = false;
        gsc_fail(w, GSC_ERR_ARG);
        return GSC_INVALID_NODE;
    }
    n->flags = flags;
    n->zorder = def->zorder;
    n->alpha = 1.0f;
    n->asset_id = def->asset_id;
    n->asset_version = def->asset_id ? 1u : 0u;
    n->order = w->next_order++;
    n->on_event = def->on_event;
    n->userdata = def->userdata;
    n->st_base = n->at_base = 0.0;
    n->st_offset = n->at_offset = 0.0;
    n->last_st = n->last_at = 0.0;
    n->has_render_time = false;
    n->dirty = true;
    n->revision = 1;
    gsc_fail(w, GSC_OK);
    return GSC_ID_MAKE(n->generation, i);
}

static bool gsc_is_descendant(const GSCWorld* w, GSCNodeId id, GSCNodeId ancestor)
{
    uint32_t depth = 0;
    GSCNodeId current = id;
    while (current != GSC_INVALID_NODE && depth++ <= w->max_nodes) {
        const GSCNode* n = gsc_node_const(w, current);
        if (!n) return false;
        if (current == ancestor) return true;
        current = n->parent;
    }
    return false;
}

static bool gsc_visible_chain(const GSCWorld* w, GSCNodeId id)
{
    uint32_t depth = 0;
    GSCNodeId current = id;
    while (current != GSC_INVALID_NODE && depth++ <= w->max_nodes) {
        const GSCNode* n = gsc_node_const(w, current);
        if (!n || (n->flags & GSC_NODE_VISIBLE) == 0) return false;
        current = n->parent;
    }
    return depth <= w->max_nodes + 1;
}

static GSCResult gsc_queue_redraw(GSCWorld* w, GSCNodeId id, double delay)
{
    uint32_t i;
    GSCRedraw* free_slot = NULL;
    if (!gsc_node(w, id) || !gsc_finite_double(delay) || delay < 0.0) return GSC_ERR_ARG;
    for (i = 0; i < GSC_MAX_REDRAW; i++) {
        if (w->redraw[i].used && w->redraw[i].node == id) {
            double when = w->st + delay;
            if (when < w->redraw[i].when) w->redraw[i].when = when;
            return GSC_OK;
        }
        if (!w->redraw[i].used && !free_slot) free_slot = &w->redraw[i];
    }
    if (!free_slot) {
        w->stats.redraw_drops++;
        return GSC_ERR_FULL;
    }
    free_slot->used = true;
    free_slot->node = id;
    free_slot->when = w->st + delay;
    return GSC_OK;
}

static void gsc_touch_subtree(GSCWorld* w, GSCNodeId id)
{
    uint32_t i;
    for (i = 0; i < w->max_nodes; i++) {
        GSCNode* n = &w->nodes[i];
        GSCNodeId nid;
        if (!n->used) continue;
        nid = GSC_ID_MAKE(n->generation, i);
        if (!gsc_is_descendant(w, nid, id)) continue;
        n->dirty = true;
        n->revision = gsc_next_revision(n->revision);
    }
    for (i = 0; i < w->max_cache; i++) {
        if (w->cache[i].valid && gsc_is_descendant(w, w->cache[i].node, id)) {
            w->cache[i].valid = false;
            w->stats.invalidations++;
        }
    }
    (void)gsc_queue_redraw(w, id, 0.0);
}

GSCResult GSC_DestroyNode(GSCWorld* w, GSCNodeId id)
{
    GSCNodeId doomed[GSC_MAX_NODES];
    uint32_t count = 0, i, j;
    if (!gsc_node(w, id)) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    for (i = 0; i < w->max_nodes; i++) {
        GSCNodeId nid;
        if (!w->nodes[i].used) continue;
        nid = GSC_ID_MAKE(w->nodes[i].generation, i);
        if (gsc_is_descendant(w, nid, id)) doomed[count++] = nid;
    }
    for (i = 0; i < count; i++) {
        GSCNode* n = gsc_node(w, doomed[i]);
        if (!n) continue;
        for (j = 0; j < w->max_tracks; j++) {
            if (w->tracks[j].used && w->tracks[j].node == doomed[i]) {
                w->tracks[j].used = false;
                w->tracks[j].active = false;
            }
        }
        for (j = 0; j < w->max_transitions; j++) {
            if (w->transitions[j].used &&
                (w->transitions[j].old_root == doomed[i] || w->transitions[j].new_root == doomed[i] ||
                 w->transitions[j].control == doomed[i])) {
                w->transitions[j].used = false;
                w->transitions[j].active = false;
            }
        }
        for (j = 0; j < w->max_cache; j++) {
            if (w->cache[j].valid && w->cache[j].node == doomed[i]) {
                w->cache[j].valid = false;
                w->stats.invalidations++;
            }
        }
        for (j = 0; j < GSC_MAX_REDRAW; j++) if (w->redraw[j].node == doomed[i]) w->redraw[j].used = false;
        if (w->focus == doomed[i]) w->focus = GSC_INVALID_NODE;
        if (w->hover == doomed[i]) w->hover = GSC_INVALID_NODE;
        if (w->pressed == doomed[i]) w->pressed = GSC_INVALID_NODE;
        n->used = false;
        n->dirty = false;
        n->generation = gsc_next_generation(n->generation);
    }
    gsc_fail(w, GSC_OK);
    return GSC_OK;
}

bool GSC_NodeAlive(const GSCWorld* w, GSCNodeId id)
{
    return gsc_node_const(w, id) != NULL;
}

uint32_t GSC_NodeCount(const GSCWorld* w)
{
    uint32_t i, count = 0;
    if (!w) return 0;
    for (i = 0; i < w->max_nodes; i++) if (w->nodes[i].used) count++;
    return count;
}

GSCNodeId GSC_NodeAt(const GSCWorld* w, uint32_t index)
{
    if (!w || index >= w->max_nodes || !w->nodes[index].used) return GSC_INVALID_NODE;
    return GSC_ID_MAKE(w->nodes[index].generation, index);
}

const char* GSC_NodeName(const GSCWorld* w, GSCNodeId id)
{
    const GSCNode* n = gsc_node_const(w, id);
    return n ? n->name : NULL;
}

GSCNodeId GSC_NodeParent(const GSCWorld* w, GSCNodeId id)
{
    const GSCNode* n = gsc_node_const(w, id);
    return n ? n->parent : GSC_INVALID_NODE;
}

GSCResult GSC_SetLocal(GSCWorld* w, GSCNodeId id, const GSCTransform* t)
{
    GSCNode* n = gsc_node(w, id);
    GSCTransform local;
    if (!n || !t) return gsc_fail(w, GSC_ERR_ARG);
    local = *t;
    if (!gsc_transform_valid(&local)) return gsc_fail(w, GSC_ERR_ARG);
    if (gsc_transform_equal(&n->local, &local)) return GSC_OK;
    n->local = local;
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

GSCResult GSC_GetLocal(const GSCWorld* w, GSCNodeId id, GSCTransform* out)
{
    const GSCNode* n = gsc_node_const(w, id);
    if (!n || !out) return GSC_ERR_ARG;
    *out = n->local;
    return GSC_OK;
}

static int gsc_resolve_node(GSCWorld* w, uint32_t index, uint8_t* marks)
{
    GSCNode* n = &w->nodes[index];
    GSCNode* parent = NULL;
    GM_Mat4 t, r, s, tmp;
    if (!n->used) return 1;
    if (marks[index] == 2) return 1;
    if (marks[index] == 1) return 0;
    marks[index] = 1;
    if (n->parent != GSC_INVALID_NODE) {
        uint32_t pi = GSC_ID_INDEX(n->parent);
        if (pi >= w->max_nodes || !w->nodes[pi].used || w->nodes[pi].generation != GSC_ID_GEN(n->parent)) return 0;
        if (!gsc_resolve_node(w, pi, marks)) return 0;
        parent = &w->nodes[pi];
    }
    t = GM_Mat4Translate(n->local.pos);
    r = GM_Mat4RotQuat(&n->local.rot);
    s = GM_Mat4Scale(n->local.scale);
    tmp = GM_Mat4Mul(&t, &r);
    n->local_matrix = GM_Mat4Mul(&tmp, &s);
    if (parent) {
        n->world_matrix = GM_Mat4Mul(&parent->world_matrix, &n->local_matrix);
        n->world.pos = GM_Mat4TransformPoint(&parent->world_matrix, n->local.pos);
        n->world.rot = GM_QuatMul(&parent->world.rot, &n->local.rot);
        {
            GM_Quat normalized;
            if (!GM_QuatNorm(&n->world.rot, &normalized)) return 0;
            n->world.rot = normalized;
        }
        n->world.scale = GM_Vec3Mul(parent->world.scale, n->local.scale);
    } else {
        n->world_matrix = n->local_matrix;
        n->world = n->local;
    }
    if (!GM_Mat4Invert(&n->world_matrix, &n->inverse_world)) return 0;
    marks[index] = 2;
    return 1;
}

static GSCResult gsc_resolve_internal(GSCWorld* w, bool clear_dirty)
{
    uint8_t marks[GSC_MAX_NODES];
    uint32_t i;
    if (!w) return GSC_ERR_ARG;
    memset(marks, 0, sizeof marks);
    for (i = 0; i < w->max_nodes; i++) {
        if (w->nodes[i].used && !gsc_resolve_node(w, i, marks)) return gsc_fail(w, GSC_ERR_STATE);
    }
    if (clear_dirty) {
        for (i = 0; i < w->max_nodes; i++) if (w->nodes[i].used) w->nodes[i].dirty = false;
    }
    w->stats.resolves++;
    return GSC_OK;
}

GSCResult GSC_Resolve(GSCWorld* w)
{
    return gsc_resolve_internal(w, true);
}

GSCResult GSC_GetWorld(const GSCWorld* w, GSCNodeId id, GSCTransform* out)
{
    const GSCNode* n;
    if (!w || !out || GSC_Resolve((GSCWorld*)w) != GSC_OK) return GSC_ERR_STATE;
    n = gsc_node_const(w, id);
    if (!n) return GSC_ERR_NOT_FOUND;
    *out = n->world;
    return GSC_OK;
}

GSCResult GSC_GetWorldMatrix(const GSCWorld* w, GSCNodeId id, GM_Mat4* out)
{
    const GSCNode* n;
    if (!w || !out || GSC_Resolve((GSCWorld*)w) != GSC_OK) return GSC_ERR_STATE;
    n = gsc_node_const(w, id);
    if (!n) return GSC_ERR_NOT_FOUND;
    *out = n->world_matrix;
    return GSC_OK;
}

GSCResult GSC_GetInverseWorld(const GSCWorld* w, GSCNodeId id, GM_Mat4* out)
{
    const GSCNode* n;
    if (!w || !out || GSC_Resolve((GSCWorld*)w) != GSC_OK) return GSC_ERR_STATE;
    n = gsc_node_const(w, id);
    if (!n) return GSC_ERR_NOT_FOUND;
    *out = n->inverse_world;
    return GSC_OK;
}

GSCResult GSC_SetVisible(GSCWorld* w, GSCNodeId id, bool visible)
{
    GSCNode* n = gsc_node(w, id);
    if (!n) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    if (visible) n->flags |= GSC_NODE_VISIBLE;
    else n->flags &= ~GSC_NODE_VISIBLE;
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

GSCResult GSC_SetFocusable(GSCWorld* w, GSCNodeId id, bool focusable)
{
    GSCNode* n = gsc_node(w, id);
    if (!n) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    if (focusable) n->flags |= GSC_NODE_FOCUSABLE;
    else n->flags &= ~GSC_NODE_FOCUSABLE;
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

GSCResult GSC_SetBounds(GSCWorld* w, GSCNodeId id, GSCRect bounds)
{
    GSCNode* n = gsc_node(w, id);
    if (!n) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    if (!gsc_finite_float(bounds.x) || !gsc_finite_float(bounds.y) ||
        !gsc_finite_float(bounds.w) || !gsc_finite_float(bounds.h)) return gsc_fail(w, GSC_ERR_ARG);
    n->bounds = bounds;
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

GSCResult GSC_SetAlpha(GSCWorld* w, GSCNodeId id, float alpha)
{
    GSCNode* n = gsc_node(w, id);
    if (!n) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    if (!gsc_finite_float(alpha)) return gsc_fail(w, GSC_ERR_ARG);
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;
    if (n->alpha == alpha) return GSC_OK;
    n->alpha = alpha;
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

GSCResult GSC_SetAsset(GSCWorld* w, GSCNodeId id, uint32_t asset_id, uint32_t asset_version)
{
    GSCNode* n = gsc_node(w, id);
    if (!n) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    n->asset_id = asset_id;
    n->asset_version = asset_id ? asset_version : 0u;
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

double GSC_ShownTime(const GSCWorld* w)
{
    return w ? w->st : 0.0;
}

double GSC_AnimTime(const GSCWorld* w)
{
    return w ? w->at : 0.0;
}

GSCResult GSC_ShowNode(GSCWorld* w, GSCNodeId id, double st, double at)
{
    GSCNode* n = gsc_node(w, id);
    if (!n) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    if (!gsc_finite_double(st) || !gsc_finite_double(at)) return gsc_fail(w, GSC_ERR_ARG);
    n->st_base = st;
    n->at_base = at;
    n->st_offset = n->at_offset = 0.0;
    n->has_render_time = false;
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

static double gsc_eval_time(const GSCTrack* t)
{
    double total;
    if (t->duration <= 0.0) return 0.0;
    if (!t->active && t->repeats >= 0) {
        total = t->duration * ((double)t->repeats + 1.0);
        if (t->elapsed >= total) return t->duration;
    }
    if (t->repeats == -1 || t->elapsed >= t->duration) return fmod(t->elapsed, t->duration);
    return t->elapsed;
}

static double gsc_ease(GSCInterp interp, double t)
{
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    switch (interp) {
    case GSC_INTERP_STEP: return t >= 1.0 ? 1.0 : 0.0;
    case GSC_INTERP_SMOOTH: return t * t * (3.0 - 2.0 * t);
    case GSC_INTERP_EASE_IN: return t * t;
    case GSC_INTERP_EASE_OUT: return 1.0 - (1.0 - t) * (1.0 - t);
    case GSC_INTERP_EASE_IN_OUT:
        return t < 0.5 ? 2.0 * t * t : 1.0 - 2.0 * (1.0 - t) * (1.0 - t);
    case GSC_INTERP_LINEAR:
    default: return t;
    }
}

static GSCResult gsc_eval_track(const GSCTrack* t, double time, float out[4])
{
    uint32_t i;
    double u;
    const GSCKey* a;
    const GSCKey* b;
    if (!t || !out || t->key_count == 0) return GSC_ERR_ARG;
    if (time <= t->keys[0].time) {
        memcpy(out, t->keys[0].value, sizeof t->keys[0].value);
        return GSC_OK;
    }
    if (time >= t->keys[t->key_count - 1].time) {
        memcpy(out, t->keys[t->key_count - 1].value, sizeof t->keys[t->key_count - 1].value);
        return GSC_OK;
    }
    for (i = 0; i + 1 < t->key_count; i++) {
        a = &t->keys[i];
        b = &t->keys[i + 1];
        if (time <= b->time) {
            u = (time - a->time) / (b->time - a->time);
            u = gsc_ease(b->interp, u);
            if (t->property == GSC_TRACK_ROT) {
                GM_Quat qa = {a->value[0], a->value[1], a->value[2], a->value[3]};
                GM_Quat qb = {b->value[0], b->value[1], b->value[2], b->value[3]};
                GM_Quat q;
                if (!GM_QuatSlerp(&qa, &qb, (float)u, &q)) {
                    q.x = qa.x + (qb.x - qa.x) * (float)u;
                    q.y = qa.y + (qb.y - qa.y) * (float)u;
                    q.z = qa.z + (qb.z - qa.z) * (float)u;
                    q.w = qa.w + (qb.w - qa.w) * (float)u;
                    if (!GM_QuatNorm(&q, &q)) return GSC_ERR_STATE;
                }
                out[0] = q.x; out[1] = q.y; out[2] = q.z; out[3] = q.w;
            } else if (t->property == GSC_TRACK_POS || t->property == GSC_TRACK_SCALE) {
                uint32_t k;
                for (k = 0; k < 3; k++) out[k] = a->value[k] + (b->value[k] - a->value[k]) * (float)u;
                out[3] = 0.0f;
            } else {
                out[0] = a->value[0] + (b->value[0] - a->value[0]) * (float)u;
                out[1] = out[2] = out[3] = 0.0f;
            }
            return GSC_OK;
        }
    }
    memcpy(out, t->keys[t->key_count - 1].value, sizeof t->keys[t->key_count - 1].value);
    return GSC_OK;
}

static void gsc_track_property(const GSCNode* n, GSCTrackProperty property, float out[4])
{
    memset(out, 0, 4 * sizeof(float));
    switch (property) {
    case GSC_TRACK_POS_X: out[0] = n->local.pos.x; break;
    case GSC_TRACK_POS_Y: out[0] = n->local.pos.y; break;
    case GSC_TRACK_POS_Z: out[0] = n->local.pos.z; break;
    case GSC_TRACK_ROT:
        out[0] = n->local.rot.x; out[1] = n->local.rot.y;
        out[2] = n->local.rot.z; out[3] = n->local.rot.w;
        break;
    case GSC_TRACK_SCALE_X: out[0] = n->local.scale.x; break;
    case GSC_TRACK_SCALE_Y: out[0] = n->local.scale.y; break;
    case GSC_TRACK_SCALE_Z: out[0] = n->local.scale.z; break;
    case GSC_TRACK_POS:
        out[0] = n->local.pos.x; out[1] = n->local.pos.y; out[2] = n->local.pos.z;
        break;
    case GSC_TRACK_SCALE:
        out[0] = n->local.scale.x; out[1] = n->local.scale.y; out[2] = n->local.scale.z;
        break;
    case GSC_TRACK_ALPHA: out[0] = n->alpha; break;
    case GSC_TRACK_VISIBLE: out[0] = (n->flags & GSC_NODE_VISIBLE) ? 1.0f : 0.0f; break;
    }
}

static void gsc_apply_track(GSCWorld* w, GSCTrack* t)
{
    GSCNode* n = gsc_node(w, t->node);
    float value[4];
    bool changed = false;
    if (!n || gsc_eval_track(t, gsc_eval_time(t), value) != GSC_OK) return;
    switch (t->property) {
    case GSC_TRACK_POS_X:
        if (n->local.pos.x != value[0]) { n->local.pos.x = value[0]; changed = true; }
        break;
    case GSC_TRACK_POS_Y:
        if (n->local.pos.y != value[0]) { n->local.pos.y = value[0]; changed = true; }
        break;
    case GSC_TRACK_POS_Z:
        if (n->local.pos.z != value[0]) { n->local.pos.z = value[0]; changed = true; }
        break;
    case GSC_TRACK_ROT: {
        GM_Quat q = {value[0], value[1], value[2], value[3]};
        GM_Quat normalized;
        if (!GM_QuatNorm(&q, &normalized)) return;
        q = normalized;
        if (n->local.rot.x != q.x || n->local.rot.y != q.y ||
            n->local.rot.z != q.z || n->local.rot.w != q.w) {
            n->local.rot = q;
            changed = true;
        }
        break;
    }
    case GSC_TRACK_SCALE_X:
        if (value[0] == 0.0f) return;
        if (n->local.scale.x != value[0]) { n->local.scale.x = value[0]; changed = true; }
        break;
    case GSC_TRACK_SCALE_Y:
        if (value[0] == 0.0f) return;
        if (n->local.scale.y != value[0]) { n->local.scale.y = value[0]; changed = true; }
        break;
    case GSC_TRACK_SCALE_Z:
        if (value[0] == 0.0f) return;
        if (n->local.scale.z != value[0]) { n->local.scale.z = value[0]; changed = true; }
        break;
    case GSC_TRACK_POS:
        if (n->local.pos.x != value[0] || n->local.pos.y != value[1] || n->local.pos.z != value[2]) {
            n->local.pos = (GM_Vec3){value[0], value[1], value[2]};
            changed = true;
        }
        break;
    case GSC_TRACK_SCALE:
        if (value[0] == 0.0f || value[1] == 0.0f || value[2] == 0.0f) return;
        if (n->local.scale.x != value[0] || n->local.scale.y != value[1] || n->local.scale.z != value[2]) {
            n->local.scale = (GM_Vec3){value[0], value[1], value[2]};
            changed = true;
        }
        break;
    case GSC_TRACK_ALPHA: {
        float a = value[0];
        if (a < 0.0f) a = 0.0f;
        if (a > 1.0f) a = 1.0f;
        if (n->alpha != a) { n->alpha = a; changed = true; }
        break;
    }
    case GSC_TRACK_VISIBLE: {
        bool visible = value[0] >= 0.5f;
        bool old = (n->flags & GSC_NODE_VISIBLE) != 0;
        if (old != visible) {
            if (visible) n->flags |= GSC_NODE_VISIBLE;
            else n->flags &= ~GSC_NODE_VISIBLE;
            changed = true;
        }
        break;
    }
    }
    if (changed) gsc_touch_subtree(w, t->node);
}

GSCTrackId GSC_AddTrack(GSCWorld* w, const GSCTrackDef* def)
{
    GSCKey keys[GSC_MAX_KEYS];
    uint32_t i, count, slot = GSC_MAX_TRACKS;
    GSCTrack* t;
    double duration;
    if (!w || !def || !gsc_node(w, def->node) || !def->keys || def->key_count == 0 ||
        def->key_count > GSC_MAX_KEYS || def->property < GSC_TRACK_POS_X || def->property > GSC_TRACK_SCALE ||
        def->repeats < -1 || !gsc_finite_double(def->time_scale) || def->time_scale < 0.0 ||
        (def->from_current && !def->replace)) {
        gsc_fail(w, GSC_ERR_ARG);
        return GSC_INVALID_TRACK;
    }
    count = def->key_count;
    if (def->from_current) {
        GSCKey current;
        memset(&current, 0, sizeof current);
        current.time = 0.0;
        current.interp = GSC_INTERP_LINEAR;
        gsc_track_property(gsc_node(w, def->node), def->property, current.value);
        if (def->keys[0].time == 0.0) {
            keys[0] = def->keys[0];
            memcpy(keys[0].value, current.value, sizeof current.value);
            for (i = 1; i < count; i++) keys[i] = def->keys[i];
        } else {
            if (count >= GSC_MAX_KEYS) {
                gsc_fail(w, GSC_ERR_FULL);
                return GSC_INVALID_TRACK;
            }
            keys[0] = current;
            for (i = 0; i < count; i++) keys[i + 1] = def->keys[i];
            count++;
        }
    } else {
        for (i = 0; i < count; i++) keys[i] = def->keys[i];
    }
    for (i = 0; i < count; i++) {
        uint32_t j;
        if (!gsc_finite_double(keys[i].time) || keys[i].time < 0.0 ||
            (i > 0 && keys[i].time <= keys[i - 1].time) || keys[i].interp < GSC_INTERP_LINEAR ||
            keys[i].interp > GSC_INTERP_EASE_IN_OUT) {
            gsc_fail(w, GSC_ERR_ARG);
            return GSC_INVALID_TRACK;
        }
        for (j = 0; j < 4; j++) if (!gsc_finite_float(keys[i].value[j])) {
            gsc_fail(w, GSC_ERR_ARG);
            return GSC_INVALID_TRACK;
        }
        if ((def->property == GSC_TRACK_SCALE &&
             (keys[i].value[0] == 0.0f || keys[i].value[1] == 0.0f || keys[i].value[2] == 0.0f)) ||
            (def->property == GSC_TRACK_SCALE_X && keys[i].value[0] == 0.0f) ||
            (def->property == GSC_TRACK_SCALE_Y && keys[i].value[0] == 0.0f) ||
            (def->property == GSC_TRACK_SCALE_Z && keys[i].value[0] == 0.0f)) {
            gsc_fail(w, GSC_ERR_ARG);
            return GSC_INVALID_TRACK;
        }
        if (def->property == GSC_TRACK_ROT) {
            GM_Quat q = {keys[i].value[0], keys[i].value[1], keys[i].value[2], keys[i].value[3]};
            if (!GM_QuatNorm(&q, &q)) {
                gsc_fail(w, GSC_ERR_ARG);
                return GSC_INVALID_TRACK;
            }
            keys[i].value[0] = q.x; keys[i].value[1] = q.y;
            keys[i].value[2] = q.z; keys[i].value[3] = q.w;
        }
    }
    duration = keys[count - 1].time;
    if (def->replace) {
        for (i = 0; i < w->max_tracks; i++) {
            if (w->tracks[i].used && w->tracks[i].node == def->node &&
                w->tracks[i].property == def->property) {
                w->tracks[i].used = false;
                w->tracks[i].active = false;
                w->tracks[i].paused = false;
            }
        }
    }
    for (i = 0; i < w->max_tracks; i++) if (!w->tracks[i].used) { slot = i; break; }
    if (slot == GSC_MAX_TRACKS) {
        gsc_fail(w, GSC_ERR_FULL);
        return GSC_INVALID_TRACK;
    }
    t = &w->tracks[slot];
    t->generation = gsc_next_generation(t->generation);
    t->used = true;
    t->active = duration > 0.0;
    t->paused = false;
    t->node = def->node;
    t->property = def->property;
    t->key_count = count;
    memcpy(t->keys, keys, count * sizeof(GSCKey));
    if (count < GSC_MAX_KEYS) memset(&t->keys[count], 0, (GSC_MAX_KEYS - count) * sizeof(GSCKey));
    t->duration = duration;
    t->elapsed = 0.0;
    t->repeats = def->repeats;
    t->time_scale = def->time_scale;
    gsc_apply_track(w, t);
    gsc_fail(w, GSC_OK);
    return GSC_ID_MAKE(t->generation, slot);
}

GSCResult GSC_StopTrack(GSCWorld* w, GSCTrackId id)
{
    GSCTrack* t = gsc_track(w, id);
    if (!t) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    t->used = false;
    t->active = false;
    t->paused = false;
    return GSC_OK;
}

GSCResult GSC_PauseTrack(GSCWorld* w, GSCTrackId id, bool paused)
{
    GSCTrack* t = gsc_track(w, id);
    if (!t) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    t->paused = paused;
    return GSC_OK;
}

GSCResult GSC_SeekTrack(GSCWorld* w, GSCTrackId id, double time)
{
    GSCTrack* t = gsc_track(w, id);
    double total;
    if (!t) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    if (!gsc_finite_double(time) || time < 0.0) return gsc_fail(w, GSC_ERR_ARG);
    if (t->duration <= 0.0) {
        t->elapsed = 0.0;
        t->active = false;
    } else if (t->repeats == -1) {
        t->elapsed = time;
        t->active = true;
    } else {
        total = t->duration * ((double)t->repeats + 1.0);
        if (time >= total) {
            t->elapsed = total;
            t->active = false;
        } else {
            t->elapsed = time;
            t->active = true;
        }
    }
    gsc_apply_track(w, t);
    return GSC_OK;
}

bool GSC_TrackActive(const GSCWorld* w, GSCTrackId id)
{
    const GSCTrack* t = gsc_track_const(w, id);
    return t && t->active;
}

GSCResult GSC_TrackValue(const GSCWorld* w, GSCTrackId id, float out[4])
{
    const GSCTrack* t = gsc_track_const(w, id);
    if (!t || !out) return GSC_ERR_ARG;
    return gsc_eval_track(t, gsc_eval_time(t), out);
}

void GSC_Tick(GSCWorld* w, double dt_shown, double dt_anim)
{
    uint32_t i;
    bool dirty = false;
    if (!w) return;
    if (!gsc_finite_double(dt_shown) || dt_shown < 0.0) dt_shown = 0.0;
    if (!gsc_finite_double(dt_anim) || dt_anim < 0.0) dt_anim = 0.0;
    {
        double next_st = w->st + dt_shown;
        double next_at = w->at + dt_anim;
        if (gsc_finite_double(next_st)) w->st = next_st;
        if (gsc_finite_double(next_at)) w->at = next_at;
    }
    for (i = 0; i < w->max_transitions; i++) {
        GSCTransition* t = &w->transitions[i];
        if (!t->used || !t->active) continue;
        {
            double next_elapsed = t->elapsed + dt_shown;
            t->elapsed = gsc_finite_double(next_elapsed) ? next_elapsed : t->duration;
        }
        if (t->elapsed >= t->duration) {
            t->elapsed = t->duration;
            t->active = false;
        }
    }
    for (i = 0; i < w->max_tracks; i++) {
        GSCTrack* t = &w->tracks[i];
        double total;
        if (!t->used || !t->active || t->paused || t->time_scale == 0.0) continue;
        {
            double delta = dt_anim * t->time_scale;
            double next_elapsed = t->elapsed + delta;
            if (!gsc_finite_double(delta) || !gsc_finite_double(next_elapsed)) continue;
            t->elapsed = next_elapsed;
        }
        if (t->duration <= 0.0) {
            t->active = false;
            gsc_apply_track(w, t);
            dirty = true;
            continue;
        }
        if (t->repeats >= 0) {
            total = t->duration * ((double)t->repeats + 1.0);
            if (t->elapsed >= total) {
                t->elapsed = total;
                t->active = false;
            }
        }
        gsc_apply_track(w, t);
        dirty = true;
    }
    if (dirty) (void)gsc_resolve_internal(w, true);
}

const GSCRRender* GSC_Render(GSCWorld* w, GSCNodeId id, float width, float height, double st, double at)
{
    GSCNode* n;
    GSCCacheEntry* entry = NULL;
    GSCCacheEntry* invalid = NULL;
    double local_st, local_at, base_st, base_at;
    uint32_t i;
    if (!w || w->max_cache == 0 || !gsc_finite_float(width) || !gsc_finite_float(height) || width < 0.0f || height < 0.0f ||
        !gsc_finite_double(st) || !gsc_finite_double(at)) {
        gsc_fail(w, GSC_ERR_ARG);
        return NULL;
    }
    n = gsc_node(w, id);
    if (!n) {
        gsc_fail(w, GSC_ERR_NOT_FOUND);
        return NULL;
    }
    if (GSC_Resolve(w) != GSC_OK) return NULL;
    local_st = st - n->st_base + n->st_offset;
    local_at = at - n->at_base + n->at_offset;
    if (n->has_render_time && local_st < n->last_st) {
        n->st_offset += n->last_st - local_st;
        local_st = n->last_st;
    }
    if (n->has_render_time && local_at < n->last_at) {
        n->at_offset += n->last_at - local_at;
        local_at = n->last_at;
    }
    n->last_st = local_st;
    n->last_at = local_at;
    n->has_render_time = true;
    base_st = st - local_st;
    base_at = at - local_at;
    for (i = 0; i < w->max_cache; i++) {
        GSCCacheEntry* c = &w->cache[i];
        if (!c->valid) {
            if (!invalid) invalid = c;
            continue;
        }
        if (c->node == id && c->node_generation == n->generation && c->revision == n->revision &&
            c->asset_version == n->asset_version && c->width == width && c->height == height &&
            c->st_base == base_st && c->at_base == base_at) {
            entry = c;
            break;
        }
    }
    if (entry) {
        entry->last_used = ++w->serial;
        entry->render.st = local_st;
        entry->render.at = local_at;
        entry->render.world = n->world_matrix;
        w->stats.cache_hits++;
        return &entry->render;
    }
    if (!invalid) {
        invalid = &w->cache[w->cache_cursor % w->max_cache];
        w->cache_cursor = (w->cache_cursor + 1) % w->max_cache;
        if (invalid->valid) w->stats.cache_evictions++;
    }
    memset(invalid, 0, sizeof *invalid);
    invalid->valid = true;
    invalid->node = id;
    invalid->node_generation = n->generation;
    invalid->revision = n->revision;
    invalid->asset_version = n->asset_version;
    invalid->width = width;
    invalid->height = height;
    invalid->st_base = base_st;
    invalid->at_base = base_at;
    invalid->render.node = id;
    invalid->render.revision = n->revision;
    invalid->render.width = width;
    invalid->render.height = height;
    invalid->render.st = local_st;
    invalid->render.at = local_at;
    invalid->render.world = n->world_matrix;
    invalid->render.serial = ++w->serial;
    invalid->last_used = invalid->render.serial;
    w->stats.cache_misses++;
    return &invalid->render;
}

GSCResult GSC_Invalidate(GSCWorld* w, GSCNodeId id)
{
    if (!gsc_node(w, id)) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    gsc_touch_subtree(w, id);
    return GSC_OK;
}

GSCResult GSC_InvalidateAsset(GSCWorld* w, uint32_t asset_id, uint32_t new_version)
{
    uint32_t i, found = 0;
    if (!w || asset_id == 0) return gsc_fail(w, GSC_ERR_ARG);
    for (i = 0; i < w->max_nodes; i++) {
        GSCNodeId nid;
        if (!w->nodes[i].used || w->nodes[i].asset_id != asset_id) continue;
        nid = GSC_ID_MAKE(w->nodes[i].generation, i);
        w->nodes[i].asset_version = new_version;
        gsc_touch_subtree(w, nid);
        found++;
    }
    return found ? GSC_OK : gsc_fail(w, GSC_ERR_NOT_FOUND);
}

GSCResult GSC_Redraw(GSCWorld* w, GSCNodeId id, double delay)
{
    if (!w) return GSC_ERR_ARG;
    return gsc_queue_redraw(w, id, delay);
}

uint32_t GSC_PopRedraw(GSCWorld* w, GSCNodeId* out, uint32_t cap)
{
    uint32_t count = 0;
    if (!w || (!out && cap)) return 0;
    while (count < cap) {
        uint32_t i, best = GSC_MAX_REDRAW;
        double when = 0.0;
        for (i = 0; i < GSC_MAX_REDRAW; i++) {
            if (!w->redraw[i].used || w->redraw[i].when > w->st) continue;
            if (best == GSC_MAX_REDRAW || w->redraw[i].when < when ||
                (w->redraw[i].when == when && i < best)) {
                best = i;
                when = w->redraw[i].when;
            }
        }
        if (best == GSC_MAX_REDRAW) break;
        out[count++] = w->redraw[best].node;
        w->redraw[best].used = false;
    }
    return count;
}

static bool gsc_bounds_hit(const GSCNode* n, GM_Vec3 p)
{
    return n->bounds.w > 0.0f && n->bounds.h > 0.0f &&
           p.x >= n->bounds.x && p.x < n->bounds.x + n->bounds.w &&
           p.y >= n->bounds.y && p.y < n->bounds.y + n->bounds.h;
}

GSCNodeId GSC_Pick2D(GSCWorld* w, float x, float y)
{
    uint32_t i;
    GSCNodeId best = GSC_INVALID_NODE;
    int32_t best_z = 0;
    uint64_t best_order = 0;
    if (!w || !gsc_finite_float(x) || !gsc_finite_float(y)) return GSC_INVALID_NODE;
    if (GSC_Resolve(w) != GSC_OK) return GSC_INVALID_NODE;
    for (i = 0; i < w->max_nodes; i++) {
        GSCNode* n = &w->nodes[i];
        GSCNodeId id;
        GM_Vec3 p;
        if (!n->used || !gsc_visible_chain(w, GSC_ID_MAKE(n->generation, i)) ||
            n->bounds.w <= 0.0f || n->bounds.h <= 0.0f) continue;
        id = GSC_ID_MAKE(n->generation, i);
        p = GM_Mat4TransformPoint(&n->inverse_world, (GM_Vec3){x, y, 0.0f});
        if (!gsc_bounds_hit(n, p)) continue;
        if (best == GSC_INVALID_NODE || n->zorder > best_z || (n->zorder == best_z && n->order > best_order)) {
            best = id;
            best_z = n->zorder;
            best_order = n->order;
        }
    }
    return best;
}

static bool gsc_ray_rect(GM_Vec3 o, GM_Vec3 d, GSCRect r, float* t_out)
{
    float tmin = 0.0f, tmax = 1.0e30f;
    float axes[2] = {o.x, o.y};
    float dirs[2] = {d.x, d.y};
    float mins[2] = {r.x, r.y};
    float maxs[2] = {r.x + r.w, r.y + r.h};
    int axis;
    if (r.w <= 0.0f || r.h <= 0.0f) return false;
    for (axis = 0; axis < 2; axis++) {
        if (fabsf(dirs[axis]) < 1.0e-8f) {
            if (axes[axis] < mins[axis] || axes[axis] >= maxs[axis]) return false;
        } else {
            float t1 = (mins[axis] - axes[axis]) / dirs[axis];
            float t2 = (maxs[axis] - axes[axis]) / dirs[axis];
            float tmp;
            if (t1 > t2) { tmp = t1; t1 = t2; t2 = tmp; }
            if (t1 > tmin) tmin = t1;
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) return false;
        }
    }
    *t_out = tmin;
    return true;
}

GSCNodeId GSC_PickRay(GSCWorld* w, const GM_Ray* ray)
{
    uint32_t i;
    GSCNodeId best = GSC_INVALID_NODE;
    float best_distance = 0.0f;
    int32_t best_z = 0;
    uint64_t best_order = 0;
    if (!w || !ray || !gsc_finite_float(ray->o.x) || !gsc_finite_float(ray->o.y) ||
        !gsc_finite_float(ray->o.z) || !gsc_finite_float(ray->d.x) ||
        !gsc_finite_float(ray->d.y) || !gsc_finite_float(ray->d.z)) return GSC_INVALID_NODE;
    if (GSC_Resolve(w) != GSC_OK) return GSC_INVALID_NODE;
    for (i = 0; i < w->max_nodes; i++) {
        GSCNode* n = &w->nodes[i];
        GSCNodeId id;
        GM_Vec3 o, d, hit;
        float t = -1.0f, distance;
        bool hit_ok = false;
        if (!n->used || !gsc_visible_chain(w, GSC_ID_MAKE(n->generation, i)) ||
            n->bounds.w <= 0.0f || n->bounds.h <= 0.0f) continue;
        id = GSC_ID_MAKE(n->generation, i);
        o = GM_Mat4TransformPoint(&n->inverse_world, ray->o);
        d = GM_Mat4TransformDir(&n->inverse_world, ray->d);
        if (fabsf(d.z) > 1.0e-8f) {
            t = -o.z / d.z;
            if (t >= 0.0f) {
                GM_Vec3 p = {o.x + d.x * t, o.y + d.y * t, 0.0f};
                hit_ok = gsc_bounds_hit(n, p);
            }
        } else if (fabsf(o.z) < 1.0e-5f) {
            hit_ok = gsc_ray_rect(o, d, n->bounds, &t);
        }
        if (!hit_ok || t < 0.0f) continue;
        hit = (GM_Vec3){o.x + d.x * t, o.y + d.y * t, o.z + d.z * t};
        hit = GM_Mat4TransformPoint(&n->world_matrix, hit);
        distance = GM_Vec3Dot(GM_Vec3Sub(hit, ray->o), ray->d);
        if (distance < 0.0f) continue;
        if (best == GSC_INVALID_NODE || distance < best_distance ||
            (distance == best_distance && (n->zorder > best_z || (n->zorder == best_z && n->order > best_order)))) {
            best = id;
            best_distance = distance;
            best_z = n->zorder;
            best_order = n->order;
        }
    }
    return best;
}

bool GSC_SendEvent(GSCWorld* w, GSCNodeId id, GSCEventType type, float x, float y)
{
    uint32_t depth = 0;
    GSCNodeId current = id;
    if (!w || !gsc_node(w, id) || type < GSC_EVENT_POINTER_DOWN || type > GSC_EVENT_FOCUS_LOST ||
        !gsc_finite_float(x) || !gsc_finite_float(y)) return false;
    if (GSC_Resolve(w) != GSC_OK) return false;
    while (current != GSC_INVALID_NODE && depth++ <= w->max_nodes) {
        GSCNode* n = gsc_node(w, current);
        GM_Vec3 p;
        if (!n) return false;
        if (n->on_event) {
            p = GM_Mat4TransformPoint(&n->inverse_world, (GM_Vec3){x, y, 0.0f});
            if (n->on_event(w, current, type, p.x, p.y, n->userdata)) return true;
        }
        current = n->parent;
    }
    return false;
}

GSCNodeId GSC_Pointer(GSCWorld* w, float x, float y, bool pressed)
{
    GSCNodeId picked;
    if (!w || !gsc_finite_float(x) || !gsc_finite_float(y)) {
        gsc_fail(w, GSC_ERR_ARG);
        return GSC_INVALID_NODE;
    }
    w->pointer_x = x;
    w->pointer_y = y;
    picked = GSC_Pick2D(w, x, y);
    w->hover = picked;
    if (pressed && !w->pointer_was_down) {
        w->pressed = picked;
        if (picked != GSC_INVALID_NODE) {
            GSCNode* n = gsc_node(w, picked);
            if (n && (n->flags & GSC_NODE_FOCUSABLE)) (void)GSC_SetFocus(w, picked);
            (void)GSC_SendEvent(w, picked, GSC_EVENT_POINTER_DOWN, x, y);
        }
    } else if (!pressed && w->pointer_was_down) {
        GSCNodeId target = w->pressed;
        if (target != GSC_INVALID_NODE) {
            (void)GSC_SendEvent(w, target, GSC_EVENT_POINTER_UP, x, y);
            if (target == picked) (void)GSC_SendEvent(w, target, GSC_EVENT_ACTIVATE, x, y);
        }
        w->pressed = GSC_INVALID_NODE;
    } else if (picked != GSC_INVALID_NODE) {
        (void)GSC_SendEvent(w, picked, GSC_EVENT_POINTER_MOVE, x, y);
    }
    w->pointer_was_down = pressed;
    return picked;
}

GSCResult GSC_SetFocus(GSCWorld* w, GSCNodeId id)
{
    GSCNodeId old;
    if (!w) return GSC_ERR_ARG;
    if (id != GSC_INVALID_NODE) {
        GSCNode* n = gsc_node(w, id);
        if (!n) return gsc_fail(w, GSC_ERR_NOT_FOUND);
        if ((n->flags & GSC_NODE_FOCUSABLE) == 0 || !gsc_visible_chain(w, id)) return gsc_fail(w, GSC_ERR_STATE);
    }
    old = w->focus;
    if (old == id) return GSC_OK;
    w->focus = id;
    if (old != GSC_INVALID_NODE) (void)GSC_SendEvent(w, old, GSC_EVENT_FOCUS_LOST, w->pointer_x, w->pointer_y);
    if (id != GSC_INVALID_NODE) (void)GSC_SendEvent(w, id, GSC_EVENT_FOCUS_GAINED, w->pointer_x, w->pointer_y);
    return GSC_OK;
}

GSCNodeId GSC_GetFocus(const GSCWorld* w)
{
    return w ? w->focus : GSC_INVALID_NODE;
}

GSCResult GSC_FocusOrdered(GSCWorld* w, int delta)
{
    GSCNodeId list[GSC_MAX_NODES];
    uint32_t count = 0, i, j, current = GSC_MAX_NODES;
    if (!w || delta == 0) return gsc_fail(w, GSC_ERR_ARG);
    for (i = 0; i < w->max_nodes; i++) {
        GSCNodeId id;
        GSCNode* n = &w->nodes[i];
        if (!n->used || (n->flags & GSC_NODE_FOCUSABLE) == 0) continue;
        id = GSC_ID_MAKE(n->generation, i);
        if (!gsc_visible_chain(w, id)) continue;
        j = count;
        while (j > 0) {
            GSCNode* prev = gsc_node(w, list[j - 1]);
            if (prev && prev->order <= n->order) break;
            list[j] = list[j - 1];
            j--;
        }
        list[j] = id;
        count++;
    }
    if (!count) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    for (i = 0; i < count; i++) if (list[i] == w->focus) { current = i; break; }
    if (current == GSC_MAX_NODES) {
        return GSC_SetFocus(w, delta > 0 ? list[0] : list[count - 1]);
    }
    if (delta > 0) current = (current + 1) % count;
    else current = (current + count - 1) % count;
    return GSC_SetFocus(w, list[current]);
}

GSCResult GSC_FocusNearest(GSCWorld* w, float dx, float dy)
{
    GSCNode* current;
    GM_Vec3 origin, dir;
    float len;
    uint32_t i;
    GSCNodeId best = GSC_INVALID_NODE;
    float best_score = 0.0f;
    uint64_t best_order = 0;
    if (!w || !gsc_finite_float(dx) || !gsc_finite_float(dy) || (dx == 0.0f && dy == 0.0f)) return gsc_fail(w, GSC_ERR_ARG);
    current = gsc_node(w, w->focus);
    if (!current || GSC_Resolve(w) != GSC_OK) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    origin = GM_Mat4TransformPoint(&current->world_matrix,
        (GM_Vec3){current->bounds.x + current->bounds.w * 0.5f,
                  current->bounds.y + current->bounds.h * 0.5f, 0.0f});
    dir = (GM_Vec3){dx, dy, 0.0f};
    len = sqrtf(dx * dx + dy * dy);
    dir.x /= len; dir.y /= len;
    for (i = 0; i < w->max_nodes; i++) {
        GSCNode* n = &w->nodes[i];
        GSCNodeId id;
        GM_Vec3 center, v;
        float dist2, dot, perp2, score;
        if (!n->used || n == current || (n->flags & GSC_NODE_FOCUSABLE) == 0) continue;
        id = GSC_ID_MAKE(n->generation, i);
        if (!gsc_visible_chain(w, id)) continue;
        center = GM_Mat4TransformPoint(&n->world_matrix,
            (GM_Vec3){n->bounds.x + n->bounds.w * 0.5f, n->bounds.y + n->bounds.h * 0.5f, 0.0f});
        v = GM_Vec3Sub(center, origin);
        dist2 = GM_Vec3LenSq(v);
        dot = v.x * dir.x + v.y * dir.y;
        if (dot <= 0.0f) continue;
        perp2 = dist2 - dot * dot;
        if (perp2 < 0.0f) perp2 = 0.0f;
        score = perp2 / (dot * dot) + dist2 * 1.0e-6f;
        if (best == GSC_INVALID_NODE || score < best_score ||
            (score == best_score && n->order < best_order)) {
            best = id;
            best_score = score;
            best_order = n->order;
        }
    }
    if (best == GSC_INVALID_NODE) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    return GSC_SetFocus(w, best);
}

void GSC_GestureStart(GSCWorld* w, float x, float y)
{
    if (!w || !gsc_finite_float(x) || !gsc_finite_float(y)) {
        if (w) w->gesture_active = false;
        return;
    }
    w->gesture_active = true;
    w->gesture_x = w->gesture_last_x = x;
    w->gesture_y = w->gesture_last_y = y;
    w->gesture_current_length = 0.0f;
    w->gesture_current_direction = GSC_GESTURE_NONE;
    memset(&w->gesture_result, 0, sizeof w->gesture_result);
}

static void gsc_gesture_append(GSCWorld* w, int direction)
{
    uint32_t n = w->gesture_result.count;
    if (direction == GSC_GESTURE_NONE) return;
    if (n > 0 && w->gesture_result.strokes[n - 1] == direction) return;
    if (n >= GSC_MAX_GESTURE_STROKES) {
        w->stats.event_drops++;
        return;
    }
    w->gesture_result.strokes[n] = (uint8_t)direction;
    w->gesture_result.count = n + 1;
}

void GSC_GesturePoint(GSCWorld* w, float x, float y)
{
    float dx, dy, length, angle;
    int direction;
    if (!w || !w->gesture_active || !gsc_finite_float(x) || !gsc_finite_float(y)) return;
    dx = x - w->gesture_last_x;
    dy = y - w->gesture_last_y;
    length = sqrtf(dx * dx + dy * dy);
    if (length < w->gesture_min_component) return;
    w->gesture_last_x = x;
    w->gesture_last_y = y;
    angle = atan2f(dx, -dy) * 180.0f / 3.14159265358979323846f + 22.5f;
    while (angle < 0.0f) angle += 360.0f;
    while (angle >= 360.0f) angle -= 360.0f;
    direction = (int)(angle / 45.0f) % 8;
    if (direction == w->gesture_current_direction) {
        w->gesture_current_length += length;
    } else {
        if (w->gesture_current_length > w->gesture_min_stroke) gsc_gesture_append(w, w->gesture_current_direction);
        w->gesture_current_direction = direction;
        w->gesture_current_length = length;
    }
}

GSCResult GSC_GestureFinish(GSCWorld* w, GSCGestureResult* out)
{
    if (!w || !out || !w->gesture_active) return gsc_fail(w, GSC_ERR_STATE);
    if (w->gesture_current_length > w->gesture_min_stroke) gsc_gesture_append(w, w->gesture_current_direction);
    *out = w->gesture_result;
    w->gesture_active = false;
    return GSC_OK;
}

void GSC_GestureCancel(GSCWorld* w)
{
    if (w) w->gesture_active = false;
}

GSCTransitionId GSC_StartTransition(GSCWorld* w, const GSCTransitionDef* def)
{
    uint32_t i, slot = GSC_MAX_TRANSITIONS;
    GSCTransition* t;
    if (!w || !def || !gsc_node(w, def->old_root) || !gsc_node(w, def->new_root) ||
        def->type < GSC_TRANSITION_DISSOLVE || def->type > GSC_TRANSITION_MASK ||
        !gsc_finite_double(def->duration) || def->duration <= 0.0 ||
        def->warp < GSC_INTERP_LINEAR || def->warp > GSC_INTERP_EASE_IN_OUT ||
        (def->type == GSC_TRANSITION_MASK && !gsc_node(w, def->control))) {
        gsc_fail(w, GSC_ERR_ARG);
        return GSC_INVALID_TRANSITION;
    }
    for (i = 0; i < w->max_transitions; i++) {
        if (!w->transitions[i].used || !w->transitions[i].active) { slot = i; break; }
    }
    if (slot == GSC_MAX_TRANSITIONS) {
        gsc_fail(w, GSC_ERR_FULL);
        return GSC_INVALID_TRANSITION;
    }
    t = &w->transitions[slot];
    t->generation = gsc_next_generation(t->generation);
    t->used = true;
    t->active = true;
    t->old_root = def->old_root;
    t->new_root = def->new_root;
    t->control = def->control;
    t->type = def->type;
    t->duration = def->duration;
    t->elapsed = 0.0;
    t->warp = def->warp;
    t->reverse = def->reverse;
    gsc_fail(w, GSC_OK);
    return GSC_ID_MAKE(t->generation, slot);
}

GSCResult GSC_StopTransition(GSCWorld* w, GSCTransitionId id)
{
    GSCTransition* t = gsc_transition(w, id);
    if (!t) return gsc_fail(w, GSC_ERR_NOT_FOUND);
    t->used = false;
    t->active = false;
    return GSC_OK;
}

GSCResult GSC_TransitionSample(const GSCWorld* w, GSCTransitionId id, GSCTransitionSample* out)
{
    const GSCTransition* t = gsc_transition_const(w, id);
    double p;
    const GSCNode* control;
    if (!t || !out) return GSC_ERR_ARG;
    if (!gsc_finite_double(t->duration) || t->duration <= 0.0) return GSC_ERR_STATE;
    p = t->elapsed / t->duration;
    if (p < 0.0) p = 0.0;
    if (p > 1.0) p = 1.0;
    p = gsc_ease(t->warp, p);
    out->active = t->active;
    out->events_enabled = !t->active || t->elapsed >= t->duration;
    out->progress = (float)p;
    out->old_weight = (float)(1.0 - p);
    out->new_weight = (float)p;
    if (t->type == GSC_TRANSITION_MASK) {
        control = gsc_node_const(w, t->control);
        out->mask = control ? control->alpha : 0.0f;
        if (t->reverse) out->mask = 1.0f - out->mask;
    } else {
        out->mask = out->new_weight;
        if (t->reverse) out->mask = 1.0f - out->mask;
    }
    return GSC_OK;
}

GSCResult GSC_TransitionRender(GSCWorld* w, GSCTransitionId id, float width, float height,
                               const GSCRRender** old_render, const GSCRRender** new_render)
{
    const GSCTransition* t = gsc_transition_const(w, id);
    const GSCRRender* a;
    const GSCRRender* b;
    if (!t || !old_render || !new_render) return GSC_ERR_ARG;
    a = GSC_Render(w, t->old_root, width, height, w->st, w->at);
    b = GSC_Render(w, t->new_root, width, height, w->st, w->at);
    if (!a || !b) return GSC_ERR_STATE;
    *old_render = a;
    *new_render = b;
    return GSC_OK;
}

uint32_t GSC_Predict(GSCWorld* w, GSCPredictFn fn, void* userdata)
{
    GSCNodeId ordered[GSC_MAX_NODES];
    uint32_t count = 0, i, j;
    if (!w || !fn) return 0;
    for (i = 0; i < w->max_nodes; i++) {
        GSCNodeId id;
        GSCNode* n = &w->nodes[i];
        if (!n->used) continue;
        id = GSC_ID_MAKE(n->generation, i);
        if (!gsc_visible_chain(w, id)) continue;
        j = count;
        while (j > 0) {
            const GSCNode* prev = gsc_node_const(w, ordered[j - 1]);
            if (prev && prev->order <= n->order) break;
            ordered[j] = ordered[j - 1];
            j--;
        }
        ordered[j] = id;
        count++;
    }
    w->predict_count = 0;
    for (i = 0; i < count; i++) {
        const GSCNode* n = gsc_node_const(w, ordered[i]);
        uint32_t asset;
        bool duplicate = false;
        if (!n || n->asset_id == 0) continue;
        asset = n->asset_id;
        for (j = 0; j < w->predict_count; j++) if (w->predict_assets[j] == asset) { duplicate = true; break; }
        if (duplicate) continue;
        if (w->predict_count >= GSC_MAX_PREDICT) {
            w->stats.event_drops++;
            break;
        }
        w->predict_assets[w->predict_count++] = asset;
        fn(asset, userdata);
    }
    return w->predict_count;
}

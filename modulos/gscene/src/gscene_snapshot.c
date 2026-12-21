#include "gscene.h"

#include <string.h>

#define GSC_SNAPSHOT_HEADER 64u
#define GSC_SNAPSHOT_NODE 188u
#define GSC_SNAPSHOT_TRACK 280u
#define GSC_SNAPSHOT_TRANSITION 56u

typedef struct {
    unsigned char* data;
    size_t capacity;
    size_t pos;
    int ok;
} GSCWriter;

typedef struct {
    const unsigned char* data;
    size_t length;
    size_t pos;
    int ok;
} GSCReader;

static void gsc_put_u16(GSCWriter* w, uint16_t v)
{
    if (w->pos + 2 > w->capacity) { w->ok = 0; return; }
    w->data[w->pos++] = (unsigned char)(v & 0xffu);
    w->data[w->pos++] = (unsigned char)((v >> 8) & 0xffu);
}

static void gsc_put_u32(GSCWriter* w, uint32_t v)
{
    if (w->pos + 4 > w->capacity) { w->ok = 0; return; }
    w->data[w->pos++] = (unsigned char)(v & 0xffu);
    w->data[w->pos++] = (unsigned char)((v >> 8) & 0xffu);
    w->data[w->pos++] = (unsigned char)((v >> 16) & 0xffu);
    w->data[w->pos++] = (unsigned char)((v >> 24) & 0xffu);
}

static void gsc_put_u64(GSCWriter* w, uint64_t v)
{
    unsigned int i;
    if (w->pos + 8 > w->capacity) { w->ok = 0; return; }
    for (i = 0; i < 8; i++) w->data[w->pos++] = (unsigned char)((v >> (i * 8)) & 0xffu);
}

static void gsc_put_bytes(GSCWriter* w, const void* data, size_t size)
{
    if (w->pos + size > w->capacity) { w->ok = 0; return; }
    memcpy(w->data + w->pos, data, size);
    w->pos += size;
}

static void gsc_put_f32(GSCWriter* w, float v)
{
    uint32_t bits;
    memcpy(&bits, &v, sizeof bits);
    gsc_put_u32(w, bits);
}

static void gsc_put_f64(GSCWriter* w, double v)
{
    uint64_t bits;
    memcpy(&bits, &v, sizeof bits);
    gsc_put_u64(w, bits);
}

static void gsc_store_u32(unsigned char* p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
    p[2] = (unsigned char)((v >> 16) & 0xffu);
    p[3] = (unsigned char)((v >> 24) & 0xffu);
}

static uint16_t gsc_get_u16(GSCReader* r)
{
    uint16_t v;
    if (r->pos + 2 > r->length) { r->ok = 0; return 0; }
    v = (uint16_t)(r->data[r->pos] | ((uint16_t)r->data[r->pos + 1] << 8));
    r->pos += 2;
    return v;
}

static uint32_t gsc_get_u32(GSCReader* r)
{
    uint32_t v;
    if (r->pos + 4 > r->length) { r->ok = 0; return 0; }
    v = (uint32_t)r->data[r->pos] | ((uint32_t)r->data[r->pos + 1] << 8) |
        ((uint32_t)r->data[r->pos + 2] << 16) | ((uint32_t)r->data[r->pos + 3] << 24);
    r->pos += 4;
    return v;
}

static uint64_t gsc_get_u64(GSCReader* r)
{
    uint64_t v = 0;
    unsigned int i;
    if (r->pos + 8 > r->length) { r->ok = 0; return 0; }
    for (i = 0; i < 8; i++) v |= (uint64_t)r->data[r->pos + i] << (i * 8);
    r->pos += 8;
    return v;
}

static void gsc_get_bytes(GSCReader* r, void* data, size_t size)
{
    if (r->pos + size > r->length) { r->ok = 0; return; }
    memcpy(data, r->data + r->pos, size);
    r->pos += size;
}

static float gsc_get_f32(GSCReader* r)
{
    uint32_t bits = gsc_get_u32(r);
    float v = 0.0f;
    if (r->ok) memcpy(&v, &bits, sizeof v);
    return v;
}

static double gsc_get_f64(GSCReader* r)
{
    uint64_t bits = gsc_get_u64(r);
    double v = 0.0;
    if (r->ok) memcpy(&v, &bits, sizeof v);
    return v;
}

static void gsc_skip(GSCReader* r, size_t size)
{
    if (r->pos + size > r->length) { r->ok = 0; return; }
    r->pos += size;
}

static uint32_t gsc_crc32(const unsigned char* data, size_t size)
{
    uint32_t crc = 0xffffffffu;
    size_t i;
    unsigned int bit;
    for (i = 0; i < size; i++) {
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++) crc = (crc >> 1) ^ (0xedb88320u & (uint32_t)-(int32_t)(crc & 1u));
    }
    return crc ^ 0xffffffffu;
}

static uint32_t gsc_snapshot_nodes(const GSCWorld* w)
{
    uint32_t i, count = 0;
    if (!w) return 0;
    for (i = 0; i < w->max_nodes; i++) if (w->nodes[i].used) count++;
    return count;
}

static uint32_t gsc_snapshot_tracks(const GSCWorld* w)
{
    uint32_t i, count = 0;
    if (!w) return 0;
    for (i = 0; i < w->max_tracks; i++) if (w->tracks[i].used) count++;
    return count;
}

static uint32_t gsc_snapshot_transitions(const GSCWorld* w)
{
    uint32_t i, count = 0;
    if (!w) return 0;
    for (i = 0; i < w->max_transitions; i++) if (w->transitions[i].used) count++;
    return count;
}

size_t GSC_SnapshotSize(const GSCWorld* w)
{
    if (!w) return 0;
    return GSC_SNAPSHOT_HEADER +
           (size_t)gsc_snapshot_nodes(w) * GSC_SNAPSHOT_NODE +
           (size_t)gsc_snapshot_tracks(w) * GSC_SNAPSHOT_TRACK +
           (size_t)gsc_snapshot_transitions(w) * GSC_SNAPSHOT_TRANSITION;
}

static void gsc_write_node(GSCWriter* w, uint32_t slot, const GSCNode* n)
{
    gsc_put_u32(w, slot);
    gsc_put_u32(w, n->generation);
    gsc_put_u32(w, n->parent);
    gsc_put_u32(w, n->flags);
    gsc_put_u32(w, (uint32_t)n->zorder);
    gsc_put_f32(w, n->local.pos.x); gsc_put_f32(w, n->local.pos.y); gsc_put_f32(w, n->local.pos.z);
    gsc_put_f32(w, n->local.rot.x); gsc_put_f32(w, n->local.rot.y);
    gsc_put_f32(w, n->local.rot.z); gsc_put_f32(w, n->local.rot.w);
    gsc_put_f32(w, n->local.scale.x); gsc_put_f32(w, n->local.scale.y); gsc_put_f32(w, n->local.scale.z);
    gsc_put_f32(w, n->bounds.x); gsc_put_f32(w, n->bounds.y);
    gsc_put_f32(w, n->bounds.w); gsc_put_f32(w, n->bounds.h);
    gsc_put_f32(w, n->alpha);
    gsc_put_u32(w, n->asset_id);
    gsc_put_u32(w, n->asset_version);
    gsc_put_u64(w, n->order);
    gsc_put_f64(w, n->st_base); gsc_put_f64(w, n->at_base);
    gsc_put_f64(w, n->st_offset); gsc_put_f64(w, n->at_offset);
    gsc_put_f64(w, n->last_st); gsc_put_f64(w, n->last_at);
    gsc_put_u32(w, n->has_render_time ? 1u : 0u);
    gsc_put_u32(w, n->dirty ? 1u : 0u);
    gsc_put_u32(w, n->revision);
    gsc_put_bytes(w, n->name, GSC_MAX_NAME + 1);
}

static void gsc_write_track(GSCWriter* w, uint32_t slot, const GSCTrack* t)
{
    uint32_t i, j;
    gsc_put_u32(w, slot);
    gsc_put_u32(w, t->generation);
    gsc_put_u32(w, t->node);
    gsc_put_u32(w, t->property);
    gsc_put_u32(w, t->key_count);
    for (i = 0; i < GSC_MAX_KEYS; i++) {
        gsc_put_f64(w, t->keys[i].time);
        for (j = 0; j < 4; j++) gsc_put_f32(w, t->keys[i].value[j]);
        gsc_put_u32(w, t->keys[i].interp);
    }
    gsc_put_f64(w, t->duration);
    gsc_put_f64(w, t->elapsed);
    gsc_put_u32(w, (uint32_t)t->repeats);
    gsc_put_f64(w, t->time_scale);
    gsc_put_u32(w, t->active ? 1u : 0u);
    gsc_put_u32(w, t->paused ? 1u : 0u);
}

static void gsc_write_transition(GSCWriter* w, uint32_t slot, const GSCTransition* t)
{
    gsc_put_u32(w, slot);
    gsc_put_u32(w, t->generation);
    gsc_put_u32(w, t->old_root);
    gsc_put_u32(w, t->new_root);
    gsc_put_u32(w, t->control);
    gsc_put_u32(w, t->type);
    gsc_put_f64(w, t->duration);
    gsc_put_f64(w, t->elapsed);
    gsc_put_u32(w, t->warp);
    gsc_put_u32(w, t->reverse ? 1u : 0u);
    gsc_put_u32(w, t->active ? 1u : 0u);
    gsc_put_u32(w, t->used ? 1u : 0u);
}

GSCResult GSC_Snapshot(const GSCWorld* w, unsigned char* out, size_t capacity)
{
    GSCWriter writer;
    size_t size;
    uint32_t i;
    uint32_t crc;
    if (!w || !out) return GSC_ERR_ARG;
    size = GSC_SnapshotSize(w);
    if (capacity < size || size < GSC_SNAPSHOT_HEADER) return GSC_ERR_ARG;
    memset(out, 0, size);
    writer.data = out;
    writer.capacity = size;
    writer.pos = 0;
    writer.ok = 1;
    gsc_put_bytes(&writer, "GSCS", 4);
    gsc_put_u16(&writer, 1);
    gsc_put_u16(&writer, GSC_SNAPSHOT_HEADER);
    gsc_put_u32(&writer, gsc_snapshot_nodes(w));
    gsc_put_u32(&writer, gsc_snapshot_tracks(w));
    gsc_put_u32(&writer, gsc_snapshot_transitions(w));
    gsc_put_u32(&writer, w->focus);
    gsc_put_u32(&writer, w->hover);
    gsc_put_u32(&writer, w->pressed);
    gsc_put_f64(&writer, w->st);
    gsc_put_f64(&writer, w->at);
    gsc_put_f32(&writer, w->pointer_x);
    gsc_put_f32(&writer, w->pointer_y);
    gsc_put_u32(&writer, w->pointer_was_down ? 1u : 0u);
    gsc_put_u32(&writer, 0);
    for (i = 0; i < w->max_nodes; i++) if (w->nodes[i].used) gsc_write_node(&writer, i, &w->nodes[i]);
    for (i = 0; i < w->max_tracks; i++) if (w->tracks[i].used) gsc_write_track(&writer, i, &w->tracks[i]);
    for (i = 0; i < w->max_transitions; i++) if (w->transitions[i].used) gsc_write_transition(&writer, i, &w->transitions[i]);
    if (!writer.ok || writer.pos != size) return GSC_ERR_STATE;
    crc = gsc_crc32(out + GSC_SNAPSHOT_HEADER, size - GSC_SNAPSHOT_HEADER);
    gsc_store_u32(out + 60, crc);
    return GSC_OK;
}

static int gsc_id_alive_or_zero(const GSCWorld* w, uint32_t id)
{
    return id == GSC_INVALID_NODE || GSC_NodeAlive(w, (GSCNodeId)id);
}

GSCResult GSC_Restore(GSCWorld* w, const unsigned char* data, size_t length)
{
    GSCReader r;
    uint16_t version, header_size;
    uint32_t node_count, track_count, transition_count;
    uint32_t focus, hover, pressed;
    double st, at;
    float pointer_x, pointer_y;
    uint32_t pointer_down, expected_crc, actual_crc;
    size_t expected;
    uint32_t i, j;
    uint32_t current_nodes, current_tracks, current_transitions;
    uint8_t dirty[GSC_MAX_NODES];
    uint64_t next_order = 0;
    GSCWorld tmp;
    GSCWorld* original = w;
    if (!w || !data || length < GSC_SNAPSHOT_HEADER) return GSC_ERR_ARG;
    r.data = data;
    r.length = length;
    r.pos = 0;
    r.ok = 1;
    {
        unsigned char magic[4];
        gsc_get_bytes(&r, magic, 4);
        if (!r.ok || memcmp(magic, "GSCS", 4) != 0) return GSC_ERR_CORRUPT;
    }
    version = gsc_get_u16(&r);
    header_size = gsc_get_u16(&r);
    node_count = gsc_get_u32(&r);
    track_count = gsc_get_u32(&r);
    transition_count = gsc_get_u32(&r);
    focus = gsc_get_u32(&r);
    hover = gsc_get_u32(&r);
    pressed = gsc_get_u32(&r);
    st = gsc_get_f64(&r);
    at = gsc_get_f64(&r);
    pointer_x = gsc_get_f32(&r);
    pointer_y = gsc_get_f32(&r);
    pointer_down = gsc_get_u32(&r);
    expected_crc = gsc_get_u32(&r);
    if (!r.ok || version != 1 || header_size != GSC_SNAPSHOT_HEADER) return GSC_ERR_CORRUPT;
    if (node_count > w->max_nodes || track_count > w->max_tracks || transition_count > w->max_transitions) return GSC_ERR_CORRUPT;
    expected = GSC_SNAPSHOT_HEADER + (size_t)node_count * GSC_SNAPSHOT_NODE +
               (size_t)track_count * GSC_SNAPSHOT_TRACK + (size_t)transition_count * GSC_SNAPSHOT_TRANSITION;
    if (length != expected) return GSC_ERR_CORRUPT;
    actual_crc = gsc_crc32(data + GSC_SNAPSHOT_HEADER, length - GSC_SNAPSHOT_HEADER);
    if (actual_crc != expected_crc) return GSC_ERR_CORRUPT;
    current_nodes = gsc_snapshot_nodes(w);
    current_tracks = gsc_snapshot_tracks(w);
    current_transitions = gsc_snapshot_transitions(w);
    if (current_nodes != node_count || current_tracks != track_count || current_transitions != transition_count) return GSC_ERR_STATE;
    if (!gsc_id_alive_or_zero(w, focus) || !gsc_id_alive_or_zero(w, hover) || !gsc_id_alive_or_zero(w, pressed)) return GSC_ERR_CORRUPT;
    r.pos = GSC_SNAPSHOT_HEADER;
    for (i = 0; i < node_count; i++) {
        uint32_t slot = gsc_get_u32(&r);
        uint32_t generation = gsc_get_u32(&r);
        uint32_t parent = gsc_get_u32(&r);
        if (!r.ok || slot >= w->max_nodes || !w->nodes[slot].used || w->nodes[slot].generation != generation ||
            !gsc_id_alive_or_zero(w, parent)) return GSC_ERR_STATE;
        gsc_skip(&r, GSC_SNAPSHOT_NODE - 12);
    }
    for (i = 0; i < track_count; i++) {
        uint32_t slot = gsc_get_u32(&r);
        uint32_t generation = gsc_get_u32(&r);
        uint32_t node = gsc_get_u32(&r);
        uint32_t property = gsc_get_u32(&r);
        uint32_t key_count = gsc_get_u32(&r);
        if (!r.ok || slot >= w->max_tracks || !w->tracks[slot].used || w->tracks[slot].generation != generation ||
            !GSC_NodeAlive(w, (GSCNodeId)node) || property > GSC_TRACK_SCALE || key_count == 0 || key_count > GSC_MAX_KEYS) return GSC_ERR_STATE;
        gsc_skip(&r, GSC_SNAPSHOT_TRACK - 20);
    }
    for (i = 0; i < transition_count; i++) {
        uint32_t slot = gsc_get_u32(&r);
        uint32_t generation = gsc_get_u32(&r);
        uint32_t old_root = gsc_get_u32(&r);
        uint32_t new_root = gsc_get_u32(&r);
        uint32_t control = gsc_get_u32(&r);
        uint32_t type = gsc_get_u32(&r);
        if (!r.ok || slot >= w->max_transitions || !w->transitions[slot].used ||
            w->transitions[slot].generation != generation || !GSC_NodeAlive(w, (GSCNodeId)old_root) ||
            !GSC_NodeAlive(w, (GSCNodeId)new_root) || type > GSC_TRANSITION_MASK ||
            (type == GSC_TRANSITION_MASK && !GSC_NodeAlive(w, (GSCNodeId)control))) return GSC_ERR_STATE;
        gsc_skip(&r, GSC_SNAPSHOT_TRANSITION - 24);
    }
    if (!r.ok || r.pos != length) return GSC_ERR_CORRUPT;
    tmp = *w;
    w = &tmp;
    r.pos = GSC_SNAPSHOT_HEADER;
    for (i = 0; i < node_count; i++) {
        uint32_t slot = gsc_get_u32(&r);
        GSCNode n;
        memset(&n, 0, sizeof n);
        n.generation = gsc_get_u32(&r);
        n.parent = gsc_get_u32(&r);
        n.flags = gsc_get_u32(&r);
        n.zorder = (int32_t)gsc_get_u32(&r);
        n.local.pos.x = gsc_get_f32(&r); n.local.pos.y = gsc_get_f32(&r); n.local.pos.z = gsc_get_f32(&r);
        n.local.rot.x = gsc_get_f32(&r); n.local.rot.y = gsc_get_f32(&r);
        n.local.rot.z = gsc_get_f32(&r); n.local.rot.w = gsc_get_f32(&r);
        n.local.scale.x = gsc_get_f32(&r); n.local.scale.y = gsc_get_f32(&r); n.local.scale.z = gsc_get_f32(&r);
        n.bounds.x = gsc_get_f32(&r); n.bounds.y = gsc_get_f32(&r);
        n.bounds.w = gsc_get_f32(&r); n.bounds.h = gsc_get_f32(&r);
        n.alpha = gsc_get_f32(&r);
        n.asset_id = gsc_get_u32(&r);
        n.asset_version = gsc_get_u32(&r);
        n.order = gsc_get_u64(&r);
        n.st_base = gsc_get_f64(&r); n.at_base = gsc_get_f64(&r);
        n.st_offset = gsc_get_f64(&r); n.at_offset = gsc_get_f64(&r);
        n.last_st = gsc_get_f64(&r); n.last_at = gsc_get_f64(&r);
        n.has_render_time = gsc_get_u32(&r) != 0;
        n.dirty = gsc_get_u32(&r) != 0;
        n.revision = gsc_get_u32(&r);
        gsc_get_bytes(&r, n.name, GSC_MAX_NAME + 1);
        n.name[GSC_MAX_NAME] = '\0';
        n.used = true;
        n.on_event = w->nodes[slot].on_event;
        n.userdata = w->nodes[slot].userdata;
        if (n.order >= next_order) next_order = n.order + 1;
        w->nodes[slot] = n;
    }
    for (i = 0; i < track_count; i++) {
        uint32_t slot = gsc_get_u32(&r);
        GSCTrack t;
        memset(&t, 0, sizeof t);
        t.generation = gsc_get_u32(&r);
        t.node = gsc_get_u32(&r);
        t.property = gsc_get_u32(&r);
        t.key_count = gsc_get_u32(&r);
        for (j = 0; j < GSC_MAX_KEYS; j++) {
            uint32_t k;
            t.keys[j].time = gsc_get_f64(&r);
            for (k = 0; k < 4; k++) t.keys[j].value[k] = gsc_get_f32(&r);
            t.keys[j].interp = gsc_get_u32(&r);
        }
        t.duration = gsc_get_f64(&r);
        t.elapsed = gsc_get_f64(&r);
        t.repeats = (int32_t)gsc_get_u32(&r);
        t.time_scale = gsc_get_f64(&r);
        t.active = gsc_get_u32(&r) != 0;
        t.paused = gsc_get_u32(&r) != 0;
        t.used = true;
        w->tracks[slot] = t;
    }
    for (i = 0; i < transition_count; i++) {
        uint32_t slot = gsc_get_u32(&r);
        GSCTransition t;
        memset(&t, 0, sizeof t);
        t.generation = gsc_get_u32(&r);
        t.old_root = gsc_get_u32(&r);
        t.new_root = gsc_get_u32(&r);
        t.control = gsc_get_u32(&r);
        t.type = gsc_get_u32(&r);
        t.duration = gsc_get_f64(&r);
        t.elapsed = gsc_get_f64(&r);
        t.warp = gsc_get_u32(&r);
        t.reverse = gsc_get_u32(&r) != 0;
        t.active = gsc_get_u32(&r) != 0;
        t.used = gsc_get_u32(&r) != 0;
        w->transitions[slot] = t;
    }
    w->focus = focus;
    w->hover = hover;
    w->pressed = pressed;
    w->st = st;
    w->at = at;
    w->pointer_x = pointer_x;
    w->pointer_y = pointer_y;
    w->pointer_was_down = pointer_down != 0;
    w->next_order = next_order;
    w->serial = 0;
    w->cache_cursor = 0;
    w->predict_count = 0;
    w->gesture_active = false;
    memset(w->cache, 0, sizeof w->cache);
    memset(w->redraw, 0, sizeof w->redraw);
    memset(w->predict_assets, 0, sizeof w->predict_assets);
    memset(&w->stats, 0, sizeof w->stats);
    memset(w->gesture_result.strokes, 0, sizeof w->gesture_result.strokes);
    w->gesture_result.count = 0;
    for (i = 0; i < GSC_MAX_NODES; i++) dirty[i] = w->nodes[i].used && w->nodes[i].dirty;
    if (GSC_Resolve(w) != GSC_OK) {
        original->last_error = GSC_ERR_STATE;
        return GSC_ERR_STATE;
    }
    for (i = 0; i < w->max_nodes; i++) if (w->nodes[i].used) w->nodes[i].dirty = dirty[i] != 0;
    (void)GSC_GetStats(w);
    w->last_error = GSC_OK;
    *original = *w;
    return GSC_OK;
}

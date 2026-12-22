#include "gscene.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SNAP_CAP (64u + GSC_MAX_NODES * 188u + GSC_MAX_TRACKS * 280u + GSC_MAX_TRANSITIONS * 56u)

static GSCWorld world;
static GSCWorld other;
static unsigned char snapshot_data[SNAP_CAP];
static unsigned char snapshot_data2[SNAP_CAP];

static GSCNodeDef make_def(const char* name, GSCNodeId parent)
{
    GSCNodeDef d;
    memset(&d, 0, sizeof d);
    d.name = name;
    d.parent = parent;
    d.local = GSC_IdentityTransform();
    d.flags = GSC_NODE_VISIBLE | GSC_NODE_FOCUSABLE;
    d.bounds = (GSCRect){0.0f, 0.0f, 100.0f, 100.0f};
    return d;
}

static GSCNodeId add_node(GTTester* t, GSCWorld* w, const GSCNodeDef* d)
{
    GSCNodeId id = GSC_AddNode(w, d);
    GT_Check(t, id != GSC_INVALID_NODE, "add node: %s", GSC_NodeName(w, id) ? GSC_NodeName(w, id) : "invalid");
    return id;
}

static void test_graph(GTTester* t)
{
    GSCConfig cfg;
    GSCNodeDef d;
    GSCNodeId root, child, replacement;
    GSCTransform world_t;
    memset(&cfg, 0, sizeof cfg);
    cfg.max_nodes = 8;
    cfg.max_tracks = 8;
    cfg.max_cache = 4;
    cfg.max_transitions = 2;
    GT_CheckEqU64(t, GSC_Init(&world, &cfg), GSC_OK, "graph init");
    d = make_def("root", GSC_INVALID_NODE);
    d.local = GSC_Transform2D(10.0f, 20.0f, 0.0f, 1.0f);
    root = add_node(t, &world, &d);
    d = make_def("child", root);
    d.local = GSC_Transform2D(5.0f, 0.0f, 3.14159265f * 0.5f, 2.0f);
    child = add_node(t, &world, &d);
    GT_CheckEqU64(t, GSC_Resolve(&world), GSC_OK, "resolve graph");
    GT_CheckEqU64(t, GSC_GetWorld(&world, child, &world_t), GSC_OK, "get child world");
    GT_CheckEqF64(t, world_t.pos.x, 15.0, 0.0001, "child world x");
    GT_CheckEqF64(t, world_t.pos.y, 20.0, 0.0001, "child world y");
    GT_CheckEqF64(t, world_t.scale.x, 2.0, 0.0001, "child world scale");
    {
        GSCTransform bad = GSC_IdentityTransform();
        bad.scale.x = 0.0f;
        GT_CheckEqU64(t, GSC_SetLocal(&world, root, &bad), GSC_ERR_ARG, "zero scale component rejected");
    }
    d = make_def("root", GSC_INVALID_NODE);
    GT_Check(t, GSC_AddNode(&world, &d) == GSC_INVALID_NODE, "duplicate names rejected");
    GT_CheckEqU64(t, GSC_DestroyNode(&world, root), GSC_OK, "destroy subtree");
    GT_Check(t, !GSC_NodeAlive(&world, child), "child destroyed with parent");
    GT_Check(t, !GSC_NodeAlive(&world, root), "old root id invalid");
    d = make_def("new", GSC_INVALID_NODE);
    replacement = add_node(t, &world, &d);
    GT_Check(t, replacement != root, "generation changes on reuse");
    GT_CheckEqU64(t, GSC_NodeCount(&world), 1, "node count after reuse");
}

static void test_cache_time(GTTester* t)
{
    GSCConfig cfg;
    GSCNodeDef d;
    GSCNodeId id;
    const GSCRRender* a;
    const GSCRRender* b;
    const GSCStats* stats;
    GSCNodeId redraw[4];
    memset(&cfg, 0, sizeof cfg);
    cfg.max_nodes = 4;
    cfg.max_tracks = 4;
    cfg.max_cache = 2;
    GT_CheckEqU64(t, GSC_Init(&world, &cfg), GSC_OK, "cache init");
    d = make_def("sprite", GSC_INVALID_NODE);
    d.asset_id = 7;
    id = add_node(t, &world, &d);
    a = GSC_Render(&world, id, 100.0f, 100.0f, 10.0, 20.0);
    b = GSC_Render(&world, id, 100.0f, 100.0f, 10.0, 20.0);
    GT_Check(t, a && b && a == b, "cache hit returns entry");
    stats = GSC_GetStats(&world);
    GT_CheckEqU64(t, stats->cache_hits, 1, "cache hit counter");
    GT_CheckEqU64(t, stats->cache_misses, 1, "cache miss counter");
    (void)GSC_Render(&world, id, 50.0f, 100.0f, 10.0, 20.0);
    stats = GSC_GetStats(&world);
    GT_CheckEqU64(t, stats->cache_misses, 2, "size is cache key");
    GT_CheckEqU64(t, GSC_ShowNode(&world, id, 100.0, 200.0), GSC_OK, "show node");
    GSC_Tick(&world, 10.0, 5.0);
    a = GSC_Render(&world, id, 100.0f, 100.0f, 110.0, 205.0);
    GT_Check(t, a != NULL, "render after show");
    GT_CheckEqF64(t, a->st, 10.0, 0.0001, "shown local time");
    GT_CheckEqF64(t, a->at, 5.0, 0.0001, "animation local time");
    b = GSC_Render(&world, id, 100.0f, 100.0f, 105.0, 202.0);
    GT_Check(t, b != NULL, "backwards render");
    GT_CheckEqF64(t, b->st, 10.0, 0.0001, "shown time cannot go backwards");
    GT_CheckEqF64(t, b->at, 5.0, 0.0001, "anim time cannot go backwards");
    while (GSC_PopRedraw(&world, redraw, 4) > 0) {}
    GT_CheckEqU64(t, GSC_Redraw(&world, id, 5.0), GSC_OK, "queue redraw");
    GT_CheckEqU64(t, GSC_PopRedraw(&world, redraw, 4), 0, "future redraw not due");
    GSC_Tick(&world, 5.0, 0.0);
    GT_CheckEqU64(t, GSC_PopRedraw(&world, redraw, 4), 1, "due redraw");
    GT_Check(t, redraw[0] == id, "redraw id");
    GT_CheckEqU64(t, GSC_InvalidateAsset(&world, 7, 9), GSC_OK, "asset invalidation");
    GT_CheckEqU64(t, GSC_InvalidateAsset(&world, 99, 1), GSC_ERR_NOT_FOUND, "missing asset invalidation");
}

static GSCTrackId add_scalar_track(GTTester* t, GSCWorld* w, GSCNodeId node, int32_t repeats)
{
    GSCTrackDef d;
    GSCKey keys[2];
    memset(&d, 0, sizeof d);
    memset(keys, 0, sizeof keys);
    d.node = node;
    d.property = GSC_TRACK_POS_X;
    d.keys = keys;
    d.key_count = 2;
    d.repeats = repeats;
    d.time_scale = 1.0;
    keys[0].time = 0.0;
    keys[0].value[0] = 0.0f;
    keys[0].interp = GSC_INTERP_LINEAR;
    keys[1].time = 1.0;
    keys[1].value[0] = 10.0f;
    keys[1].interp = GSC_INTERP_LINEAR;
    {
        GSCTrackId id = GSC_AddTrack(w, &d);
        GT_Check(t, id != GSC_INVALID_TRACK, "add scalar track");
        return id;
    }
}

static void test_tracks(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId node;
    GSCTrackId track;
    float value[4];
    GSCTransform local;
    memset(&world, 0, sizeof world);
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "tracks init");
    d = make_def("animated", GSC_INVALID_NODE);
    node = add_node(t, &world, &d);
    track = add_scalar_track(t, &world, node, 0);
    GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "track value initial");
    GT_CheckEqF64(t, value[0], 0.0, 0.0001, "track initial value");
    GSC_Tick(&world, 0.5, 0.5);
    GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "track value midpoint");
    GT_CheckEqF64(t, value[0], 5.0, 0.0001, "track midpoint value");
    GT_CheckEqU64(t, GSC_GetLocal(&world, node, &local), GSC_OK, "local after track");
    GT_CheckEqF64(t, local.pos.x, 5.0, 0.0001, "track applies local");
    GSC_Tick(&world, 0.5, 0.5);
    GT_Check(t, !GSC_TrackActive(&world, track), "one shot track finishes");
    GT_CheckEqU64(t, GSC_SeekTrack(&world, track, 0.25), GSC_OK, "seek track");
    GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "seek value");
    GT_CheckEqF64(t, value[0], 2.5, 0.0001, "seek value correct");
    GT_CheckEqU64(t, GSC_PauseTrack(&world, track, true), GSC_OK, "pause track");
    GSC_Tick(&world, 0.2, 0.2);
    GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "paused value");
    GT_CheckEqF64(t, value[0], 2.5, 0.0001, "paused track does not advance");
    GT_CheckEqU64(t, GSC_SeekTrack(&world, track, 2.0), GSC_OK, "seek past end");
    GT_Check(t, !GSC_TrackActive(&world, track), "seek past end finishes");
    track = add_scalar_track(t, &world, node, -1);
    GSC_Tick(&world, 1.25, 1.25);
    GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "loop value");
    GT_CheckEqF64(t, value[0], 2.5, 0.0001, "loop wraps");
    {
        GSCTransform bad = GSC_IdentityTransform();
        bad.scale.y = 0.0f;
        GT_CheckEqU64(t, GSC_SetLocal(&world, node, &bad), GSC_ERR_ARG, "invalid local rejected");
    }
    d.local = GSC_IdentityTransform();
    d.local.pos.x = 7.0f;
    GT_CheckEqU64(t, GSC_SetLocal(&world, node, &d.local), GSC_OK, "set current position");
    {
        GSCTrackDef from;
        GSCKey keys[1];
        memset(&from, 0, sizeof from);
        memset(keys, 0, sizeof keys);
        from.node = node;
        from.property = GSC_TRACK_POS_X;
        from.keys = keys;
        from.key_count = 1;
        from.repeats = 0;
        from.time_scale = 1.0;
        from.replace = true;
        from.from_current = true;
        keys[0].time = 1.0;
        keys[0].value[0] = 20.0f;
        keys[0].interp = GSC_INTERP_LINEAR;
        track = GSC_AddTrack(&world, &from);
        GT_Check(t, track != GSC_INVALID_TRACK, "from current track");
        GT_CheckEqU64(t, GSC_SeekTrack(&world, track, 0.5), GSC_OK, "seek from current");
        GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "from current value");
        GT_CheckEqF64(t, value[0], 13.5, 0.0001, "from current prepends value");
    }
    {
        GSCTrackDef rot;
        GSCKey keys[2];
        memset(&rot, 0, sizeof rot);
        memset(keys, 0, sizeof keys);
        rot.node = node;
        rot.property = GSC_TRACK_ROT;
        rot.keys = keys;
        rot.key_count = 2;
        rot.time_scale = 1.0;
        keys[0].time = 0.0;
        keys[0].value[3] = 1.0f;
        keys[1].time = 1.0;
        keys[1].value[2] = 1.0f;
        keys[1].value[3] = 0.0f;
        track = GSC_AddTrack(&world, &rot);
        GT_Check(t, track != GSC_INVALID_TRACK, "rotation track");
        GT_CheckEqU64(t, GSC_SeekTrack(&world, track, 0.5), GSC_OK, "seek rotation");
        GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "rotation value");
        GT_CheckEqF64(t, value[2], sqrtf(0.5f), 0.001, "quaternion slerp z");
        GT_CheckEqF64(t, value[3], sqrtf(0.5f), 0.001, "quaternion slerp w");
    }
    {
        GSCTrackDef vec;
        GSCKey keys[2];
        memset(&vec, 0, sizeof vec);
        memset(keys, 0, sizeof keys);
        vec.node = node;
        vec.property = GSC_TRACK_POS;
        vec.keys = keys;
        vec.key_count = 2;
        vec.time_scale = 1.0;
        keys[1].time = 1.0;
        keys[1].value[0] = 10.0f;
        keys[1].value[1] = 20.0f;
        keys[1].value[2] = 30.0f;
        track = GSC_AddTrack(&world, &vec);
        GT_Check(t, track != GSC_INVALID_TRACK, "vector track");
        GT_CheckEqU64(t, GSC_SeekTrack(&world, track, 0.5), GSC_OK, "seek vector");
        GT_CheckEqU64(t, GSC_TrackValue(&world, track, value), GSC_OK, "vector value");
        GT_CheckEqF64(t, value[0], 5.0, 0.0001, "vector x");
        GT_CheckEqF64(t, value[1], 10.0, 0.0001, "vector y");
        GT_CheckEqF64(t, value[2], 15.0, 0.0001, "vector z");
    }
}

typedef struct {
    uint32_t count;
    GSCEventType last;
    float x;
    float y;
    int handled;
} EventLog;

static bool event_callback(GSCWorld* w, GSCNodeId id, GSCEventType type, float x, float y, void* userdata)
{
    EventLog* log = (EventLog*)userdata;
    (void)w;
    (void)id;
    log->count++;
    log->last = type;
    log->x = x;
    log->y = y;
    return log->handled != 0;
}

static void test_input(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId bottom, top, child, parent;
    EventLog bottom_log, top_log, parent_log;
    memset(&bottom_log, 0, sizeof bottom_log);
    memset(&top_log, 0, sizeof top_log);
    memset(&parent_log, 0, sizeof parent_log);
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "input init");
    d = make_def("bottom", GSC_INVALID_NODE);
    d.zorder = 0;
    d.on_event = event_callback;
    d.userdata = &bottom_log;
    bottom = add_node(t, &world, &d);
    d = make_def("top", GSC_INVALID_NODE);
    d.zorder = 1;
    d.on_event = event_callback;
    d.userdata = &top_log;
    top = add_node(t, &world, &d);
    GT_Check(t, GSC_Pick2D(&world, 10.0f, 10.0f) == top, "pick top z order");
    GT_CheckEqU64(t, GSC_SetFocus(&world, top), GSC_OK, "set focus");
    GT_Check(t, GSC_GetFocus(&world) == top, "focus value");
    GT_CheckEqU64(t, GSC_FocusOrdered(&world, 1), GSC_OK, "ordered focus");
    GT_Check(t, GSC_GetFocus(&world) == bottom, "ordered focus wraps");
    GT_CheckEqU64(t, GSC_Pointer(&world, 10.0f, 10.0f, true), top, "pointer down picks top");
    GT_CheckEqU64(t, GSC_Pointer(&world, 10.0f, 10.0f, false), top, "pointer up picks top");
    GT_Check(t, top_log.count >= 3, "pointer events delivered");
    GT_CheckEqU64(t, top_log.last, GSC_EVENT_ACTIVATE, "activate event");
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "event propagation init");
    memset(&bottom_log, 0, sizeof bottom_log);
    memset(&top_log, 0, sizeof top_log);
    memset(&parent_log, 0, sizeof parent_log);
    d = make_def("parent", GSC_INVALID_NODE);
    d.on_event = event_callback;
    d.userdata = &parent_log;
    parent = add_node(t, &world, &d);
    d = make_def("child", parent);
    d.on_event = event_callback;
    d.userdata = &bottom_log;
    child = add_node(t, &world, &d);
    parent_log.handled = 1;
    GT_Check(t, GSC_SendEvent(&world, child, GSC_EVENT_POINTER_DOWN, 4.0f, 5.0f), "event bubbles to handled parent");
    GT_Check(t, bottom_log.count == 1 && parent_log.count == 1, "both event callbacks");
    GT_CheckEqF64(t, parent_log.x, 4.0, 0.0001, "parent event coordinates");
    GT_CheckEqU64(t, GSC_SetVisible(&world, parent, false), GSC_OK, "hide parent");
    GT_Check(t, GSC_Pick2D(&world, 4.0f, 5.0f) == GSC_INVALID_NODE, "hidden chain not pickable");
}

static void test_gestures(GTTester* t)
{
    GSCGestureResult result;
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "gesture init");
    GSC_GestureStart(&world, 0.0f, 0.0f);
    GSC_GesturePoint(&world, 0.0f, -100.0f);
    GSC_GesturePoint(&world, 100.0f, -100.0f);
    GT_CheckEqU64(t, GSC_GestureFinish(&world, &result), GSC_OK, "finish gesture");
    GT_CheckEqU64(t, result.count, 2, "gesture direction count");
    GT_Check(t, result.strokes[0] == GSC_GESTURE_UP && result.strokes[1] == GSC_GESTURE_RIGHT, "gesture directions");
    GSC_GestureStart(&world, 0.0f, 0.0f);
    GSC_GestureCancel(&world);
    GT_CheckEqU64(t, GSC_GestureFinish(&world, &result), GSC_ERR_STATE, "cancelled gesture cannot finish");
}

static void test_transitions(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId old_root, new_root, control;
    GSCTransitionDef def;
    GSCTransitionId transition;
    GSCTransitionSample sample;
    const GSCRRender* a;
    const GSCRRender* b;
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "transition init");
    d = make_def("old", GSC_INVALID_NODE);
    old_root = add_node(t, &world, &d);
    d = make_def("new", GSC_INVALID_NODE);
    new_root = add_node(t, &world, &d);
    d = make_def("control", GSC_INVALID_NODE);
    control = add_node(t, &world, &d);
    memset(&def, 0, sizeof def);
    def.old_root = old_root;
    def.new_root = new_root;
    def.type = GSC_TRANSITION_FADE;
    def.duration = 2.0;
    def.warp = GSC_INTERP_LINEAR;
    transition = GSC_StartTransition(&world, &def);
    GT_Check(t, transition != GSC_INVALID_TRANSITION, "start transition");
    GT_CheckEqU64(t, GSC_TransitionSample(&world, transition, &sample), GSC_OK, "sample transition");
    GT_CheckEqF64(t, sample.old_weight, 1.0, 0.0001, "transition initial old weight");
    GT_Check(t, !sample.events_enabled, "transition events initially disabled");
    GSC_Tick(&world, 1.0, 0.0);
    GT_CheckEqU64(t, GSC_TransitionSample(&world, transition, &sample), GSC_OK, "sample midpoint");
    GT_CheckEqF64(t, sample.new_weight, 0.5, 0.0001, "transition midpoint");
    GT_CheckEqU64(t, GSC_TransitionRender(&world, transition, 320.0f, 180.0f, &a, &b), GSC_OK, "transition render");
    GT_Check(t, a && b, "transition render roots");
    GSC_Tick(&world, 1.0, 0.0);
    GT_CheckEqU64(t, GSC_TransitionSample(&world, transition, &sample), GSC_OK, "sample end");
    GT_Check(t, !sample.active && sample.events_enabled, "transition end enables events");
    def.type = GSC_TRANSITION_MASK;
    def.control = control;
    def.duration = 1.0;
    def.reverse = true;
    GT_CheckEqU64(t, GSC_SetAlpha(&world, control, 0.25f), GSC_OK, "set mask alpha");
    transition = GSC_StartTransition(&world, &def);
    GT_CheckEqU64(t, GSC_TransitionSample(&world, transition, &sample), GSC_OK, "sample mask");
    GT_CheckEqF64(t, sample.mask, 0.75, 0.0001, "reverse mask");
}

static void test_snapshot(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId old_root, new_root;
    GSCTrackId track;
    GSCTransitionDef td;
    GSCTransitionId transition;
    const GSCStats* stats;
    size_t size;
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "snapshot init");
    d = make_def("old", GSC_INVALID_NODE);
    d.asset_id = 11;
    old_root = add_node(t, &world, &d);
    d = make_def("new", GSC_INVALID_NODE);
    new_root = add_node(t, &world, &d);
    track = add_scalar_track(t, &world, old_root, -1);
    GT_Check(t, track != GSC_INVALID_TRACK, "snapshot track");
    memset(&td, 0, sizeof td);
    td.old_root = old_root;
    td.new_root = new_root;
    td.type = GSC_TRANSITION_FADE;
    td.duration = 2.0;
    transition = GSC_StartTransition(&world, &td);
    GT_Check(t, transition != GSC_INVALID_TRANSITION, "snapshot transition");
    GSC_Tick(&world, 0.5, 0.25);
    GT_Check(t, GSC_Render(&world, old_root, 64.0f, 64.0f, 1.0, 1.0), "snapshot render cache");
    size = GSC_SnapshotSize(&world);
    GT_Check(t, size >= 64u && size <= SNAP_CAP, "snapshot size");
    GT_CheckEqU64(t, GSC_Snapshot(&world, snapshot_data, size), GSC_OK, "write snapshot");
    other = world;
    d.local.pos.x = 99.0f;
    GT_CheckEqU64(t, GSC_SetLocal(&other, old_root, &d.local), GSC_OK, "mutate before restore");
    GT_CheckEqU64(t, GSC_Restore(&other, snapshot_data, size), GSC_OK, "restore snapshot");
    GT_CheckEqU64(t, GSC_Snapshot(&other, snapshot_data2, size), GSC_OK, "snapshot restored world");
    GT_CheckBytes(t, snapshot_data, snapshot_data2, size, "snapshot round trip bytes");
    stats = GSC_GetStats(&other);
    GT_Check(t, stats && stats->cache_entries == 0 && stats->cache_hits == 0, "restore resets cache stats");
    snapshot_data[70] ^= 0x40u;
    GT_CheckEqU64(t, GSC_Restore(&other, snapshot_data, size), GSC_ERR_CORRUPT, "crc corruption rejected");
    snapshot_data[70] ^= 0x40u;
    GT_CheckEqU64(t, GSC_Restore(&other, snapshot_data, size - 1), GSC_ERR_CORRUPT, "truncated snapshot rejected");
    GT_CheckEqU64(t, GSC_Init(&other, NULL), GSC_OK, "generation init");
    d = make_def("only", GSC_INVALID_NODE);
    {
        GSCNodeId id = add_node(t, &other, &d);
        size = GSC_SnapshotSize(&other);
        GT_CheckEqU64(t, GSC_Snapshot(&other, snapshot_data, size), GSC_OK, "generation snapshot");
        GT_CheckEqU64(t, GSC_DestroyNode(&other, id), GSC_OK, "generation destroy");
        (void)add_node(t, &other, &d);
        GT_CheckEqU64(t, GSC_Restore(&other, snapshot_data, size), GSC_ERR_STATE, "generation mismatch rejected");
    }
}

static void predict_callback(uint32_t asset, void* userdata)
{
    uint32_t* count = (uint32_t*)userdata;
    (void)asset;
    (*count)++;
}

static void test_prediction(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId a, b, c;
    uint32_t count = 0;
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "prediction init");
    d = make_def("a", GSC_INVALID_NODE);
    d.asset_id = 4;
    a = add_node(t, &world, &d);
    d = make_def("b", GSC_INVALID_NODE);
    d.asset_id = 4;
    b = add_node(t, &world, &d);
    d = make_def("c", GSC_INVALID_NODE);
    d.asset_id = 8;
    c = add_node(t, &world, &d);
    (void)a; (void)b; (void)c;
    GT_CheckEqU64(t, GSC_Predict(&world, predict_callback, &count), 2, "prediction deduplicates assets");
    GT_CheckEqU64(t, count, 2, "prediction callback count");
    GT_CheckEqU64(t, GSC_SetVisible(&world, c, false), GSC_OK, "hide predicted node");
    count = 0;
    GT_CheckEqU64(t, GSC_Predict(&world, predict_callback, &count), 1, "hidden assets not predicted");
}

static void test_api_edges(GTTester* t)
{
    GSCConfig cfg;
    GSCNodeDef d;
    GSCNodeId first, second;
    GSCTransform local;
    GM_Mat4 world_matrix, inverse_matrix;
    GM_Vec3 point = {12.0f, 13.0f, 0.0f};
    GM_Vec3 roundtrip;
    GM_Ray ray;
    GSCTrackId track;
    GSCTransitionDef td;
    GSCTransitionId transition;
    GSCTransitionSample sample;
    memset(&cfg, 0, sizeof cfg);
    cfg.max_nodes = 2;
    cfg.max_tracks = 1;
    cfg.max_cache = 1;
    cfg.max_transitions = 1;
    GT_CheckEqU64(t, GSC_Init(NULL, NULL), GSC_ERR_ARG, "null world init");
    GT_CheckEqU64(t, GSC_GetError(NULL), GSC_ERR_ARG, "null world error");
    GT_CheckEqU64(t, GSC_Init(&other, &cfg), GSC_OK, "edge init");
    d = make_def("first", GSC_INVALID_NODE);
    d.flags = GSC_NODE_FOCUSABLE;
    first = add_node(t, &other, &d);
    d = make_def("second", GSC_INVALID_NODE);
    d.local.pos.x = 200.0f;
    second = add_node(t, &other, &d);
    GT_Check(t, GSC_NodeAt(&other, 0) == first && GSC_NodeAt(&other, 1) == second, "node slots");
    GT_CheckEqU64(t, GSC_NodeParent(&other, first), GSC_INVALID_NODE, "root parent");
    GT_Check(t, (other.nodes[0].flags & GSC_NODE_VISIBLE) != 0, "focusable node starts visible");
    d = make_def("overflow", GSC_INVALID_NODE);
    GT_Check(t, GSC_AddNode(&other, &d) == GSC_INVALID_NODE, "node pool full");
    GT_CheckEqU64(t, GSC_GetError(&other), GSC_ERR_FULL, "node full error");
    GT_CheckEqU64(t, GSC_GetWorldMatrix(&other, first, &world_matrix), GSC_OK, "world matrix");
    GT_CheckEqU64(t, GSC_GetInverseWorld(&other, first, &inverse_matrix), GSC_OK, "inverse matrix");
    roundtrip = GM_Mat4TransformPoint(&inverse_matrix, GM_Mat4TransformPoint(&world_matrix, point));
    GT_CheckEqF64(t, roundtrip.x, point.x, 0.001, "inverse matrix x");
    GT_CheckEqF64(t, roundtrip.y, point.y, 0.001, "inverse matrix y");
    ray.o = (GM_Vec3){50.0f, 50.0f, 10.0f};
    ray.d = (GM_Vec3){0.0f, 0.0f, -1.0f};
    GT_Check(t, GSC_PickRay(&other, &ray) == first, "ray plane pick");
    ray.d = (GM_Vec3){0.0f, 0.0f, 1.0f};
    GT_Check(t, GSC_PickRay(&other, &ray) == GSC_INVALID_NODE, "ray away misses");
    GT_CheckEqU64(t, GSC_SetBounds(&other, first, (GSCRect){0.0f, 0.0f, 10.0f, 10.0f}), GSC_OK, "set bounds");
    GT_Check(t, GSC_Pick2D(&other, 5.0f, 5.0f) == first, "pick changed bounds");
    GT_CheckEqU64(t, GSC_SetAsset(&other, first, 42, 3), GSC_OK, "set asset");
    GT_CheckEqU64(t, GSC_SetVisible(&other, first, false), GSC_OK, "hide node");
    GT_Check(t, GSC_Pick2D(&other, 5.0f, 5.0f) == GSC_INVALID_NODE, "hidden node miss");
    GT_CheckEqU64(t, GSC_SetVisible(&other, first, true), GSC_OK, "show node");
    GT_CheckEqU64(t, GSC_SetFocusable(&other, first, false), GSC_OK, "make un focusable");
    GT_CheckEqU64(t, GSC_SetFocus(&other, first), GSC_ERR_STATE, "unfocusable focus rejected");
    GT_CheckEqU64(t, GSC_SetFocusable(&other, first, true), GSC_OK, "make focusable");
    GT_CheckEqU64(t, GSC_SetFocus(&other, first), GSC_OK, "focus first");
    GT_CheckEqU64(t, GSC_FocusNearest(&other, 1.0f, 0.0f), GSC_OK, "nearest right");
    GT_Check(t, GSC_GetFocus(&other) == second, "nearest right target");
    GT_CheckEqU64(t, GSC_FocusNearest(&other, -1.0f, 0.0f), GSC_OK, "nearest left");
    GT_Check(t, GSC_GetFocus(&other) == first, "nearest left target");
    GT_CheckEqU64(t, GSC_GetLocal(&other, first, &local), GSC_OK, "get local edge");
    track = add_scalar_track(t, &other, first, 0);
    {
        GSCTrackDef duplicate;
        GSCKey keys[1];
        memset(&duplicate, 0, sizeof duplicate);
        memset(keys, 0, sizeof keys);
        duplicate.node = first;
        duplicate.property = GSC_TRACK_POS_X;
        duplicate.keys = keys;
        duplicate.key_count = 1;
        duplicate.time_scale = 1.0;
        GT_Check(t, GSC_AddTrack(&other, &duplicate) == GSC_INVALID_TRACK, "track pool full");
    }
    GT_CheckEqU64(t, GSC_StopTrack(&other, track), GSC_OK, "stop track");
    GT_Check(t, !GSC_TrackActive(&other, track), "stopped track inactive");
    track = add_scalar_track(t, &other, first, 0);
    GT_Check(t, track != GSC_INVALID_TRACK, "stopped track slot reused");
    GT_CheckEqU64(t, GSC_SeekTrack(&other, track, -1.0), GSC_ERR_ARG, "negative seek rejected");
    memset(&td, 0, sizeof td);
    td.old_root = first;
    td.new_root = second;
    td.type = GSC_TRANSITION_FADE;
    td.duration = 1.0;
    transition = GSC_StartTransition(&other, &td);
    GT_Check(t, transition != GSC_INVALID_TRANSITION, "edge transition");
    GT_Check(t, GSC_StartTransition(&other, &td) == GSC_INVALID_TRANSITION, "transition pool full");
    GT_CheckEqU64(t, GSC_StopTransition(&other, transition), GSC_OK, "stop transition");
    GT_CheckEqU64(t, GSC_TransitionSample(&other, transition, &sample), GSC_ERR_ARG, "stopped transition sample");
    transition = GSC_StartTransition(&other, &td);
    GT_Check(t, transition != GSC_INVALID_TRANSITION, "stopped transition slot reused");
    td.warp = (GSCInterp)-1;
    GT_Check(t, GSC_StartTransition(&other, &td) == GSC_INVALID_TRANSITION, "invalid transition warp");
    GT_CheckEqU64(t, GSC_Snapshot(&other, snapshot_data, 1), GSC_ERR_ARG, "small snapshot buffer");
    GT_Check(t, !GSC_SendEvent(&other, first, (GSCEventType)-1, 0.0f, 0.0f), "invalid event rejected");
    GT_Check(t, GSC_Pointer(&other, NAN, 0.0f, false) == GSC_INVALID_NODE, "nonfinite pointer rejected");
    GSC_Shutdown(&other);
    GT_CheckEqU64(t, GSC_NodeCount(&other), 0, "shutdown clears world");
}

static int fuzz_case(uint32_t caso, uint32_t a, uint32_t b, void* userdata)
{
    GSCWorld* w = (GSCWorld*)userdata;
    GSCConfig cfg;
    GSCNodeDef d;
    GSCNodeId ids[4];
    uint32_t x = a, y = b;
    uint32_t i;
    (void)caso;
    memset(&cfg, 0, sizeof cfg);
    cfg.max_nodes = 4;
    cfg.max_tracks = 8;
    cfg.max_cache = 4;
    cfg.max_transitions = 2;
    if (GSC_Init(w, &cfg) != GSC_OK) return 1;
    for (i = 0; i < 4; i++) {
        d = make_def(NULL, GSC_INVALID_NODE);
        d.local = GSC_Transform2D((float)(i * 10), 0.0f, 0.0f, 1.0f);
        ids[i] = GSC_AddNode(w, &d);
        if (ids[i] == GSC_INVALID_NODE) return 2;
    }
    for (i = 0; i < 32; i++) {
        uint32_t op;
        x = x * 1664525u + 1013904223u;
        y = y * 1103515245u + 12345u;
        op = x % 7u;
        if (op == 0) {
            GSCTransform tr = GSC_Transform2D((float)(x % 100u), (float)(y % 100u), 0.0f, 1.0f);
            if (GSC_SetLocal(w, ids[(x >> 8) % 4u], &tr) != GSC_OK) return 3;
        } else if (op == 1) {
            GSC_Tick(w, (double)(y % 3u) * 0.25, (double)(x % 3u) * 0.25);
        } else if (op == 2) {
            if (!GSC_Render(w, ids[(y >> 8) % 4u], 32.0f, 32.0f, (double)(x % 10u), (double)(y % 10u))) return 4;
        } else if (op == 3) {
            (void)GSC_Pick2D(w, (float)(x % 150u), (float)(y % 150u));
        } else if (op == 4) {
            GSCTrackDef td;
            GSCKey keys[2];
            memset(&td, 0, sizeof td);
            memset(keys, 0, sizeof keys);
            td.node = ids[(x >> 4) % 4u];
            td.property = GSC_TRACK_POS_Y;
            td.keys = keys;
            td.key_count = 2;
            td.time_scale = 1.0;
            keys[1].time = 1.0;
            keys[1].value[0] = (float)(y % 20u);
            (void)GSC_AddTrack(w, &td);
        } else if (op == 5) {
            if (GSC_Invalidate(w, ids[(y >> 4) % 4u]) != GSC_OK) return 5;
        } else {
            size_t size = GSC_SnapshotSize(w);
            if (size > SNAP_CAP || GSC_Snapshot(w, snapshot_data, size) != GSC_OK ||
                GSC_Restore(w, snapshot_data, size) != GSC_OK) return 6;
        }
        if (GSC_Resolve(w) != GSC_OK || GSC_NodeCount(w) > 4) return 7;
    }
    {
        GSCUiQuad quad;
        GSCUiCamera camera;
        GSCUiProjectedVertex projected[GSC_UI_QUAD_MAX_VERTICES];
        uint32_t count = 0, j;
        if (GSCUiQuadInit(&quad, ids[0], (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f}, 4) != GSC_OK) return 8;
        for (j = 0; j < GSC_UI_QUAD_MAX_VERTICES; j++) {
            GM_Vec3 p = quad.vertices[j];
            p.z = (float)((x >> (j % 16)) & 7u) * 0.125f;
            if (GSCUiQuadSetVertex(&quad, j % 5, j / 5, p) != GSC_OK) return 9;
        }
        camera.eye = (GM_Vec3){0.0f, 0.0f, 5.0f};
        camera.target = (GM_Vec3){0.0f, 0.0f, 0.0f};
        camera.up = (GM_Vec3){0.0f, 1.0f, 0.0f};
        camera.fov_and_deg = 45.0f;
        camera.aspect = 1.0f;
        camera.near_z = 0.1f;
        camera.far_z = 100.0f;
        if (GSCUiQuadProject(w, &quad, &camera, 64, 64, projected, &count) != GSC_OK ||
            count != GSC_UI_QUAD_MAX_VERTICES) return 10;
    }
    return 0;
}

static void test_ui(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId node;
    GSCUiQuad quad;
    GSCUiCamera camera;
    GSCUiProjectedVertex projected[GSC_UI_QUAD_MAX_VERTICES];
    GSCUiProjectedVertex projected2[GSC_UI_QUAD_MAX_VERTICES];
    GSCTransform transform;
    GM_Vec3 vertex;
    uint32_t count = 0, indices[3], row, col;
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "ui init");
    d = make_def("ui", GSC_INVALID_NODE);
    d.bounds = (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f};
    node = GSCUiQuadSpawn(&world, &d, 1, &quad);
    GT_Check(t, node != GSC_INVALID_NODE && quad.node == node, "quad spawn creates node and square");
    GT_CheckEqU64(t, GSCUiQuadInit(&quad, node, (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f}, 1), GSC_OK, "quad init");
    GT_CheckEqU64(t, GSCUiQuadVertexCount(&quad), 4, "quad vertex count");
    GT_CheckEqU64(t, GSCUiQuadTriangleCount(&quad), 2, "quad triangle count");
    GT_CheckEqU64(t, GSCUiQuadTriangle(&quad, 0, indices), GSC_OK, "quad triangle zero");
    GT_Check(t, indices[0] == 0 && indices[1] == 1 && indices[2] == 2, "quad triangle winding");
    GT_CheckEqU64(t, GSCUiQuadTriangle(&quad, 1, indices), GSC_OK, "quad triangle one");
    GT_Check(t, indices[0] == 1 && indices[1] == 3 && indices[2] == 2, "quad second winding");
    GT_CheckEqU64(t, GSCUiQuadGetVertex(&quad, 1, 1, &vertex), GSC_OK, "quad get vertex");
    GT_CheckEqF64(t, vertex.z, 0.0, 0.0001, "quad flat z");
    GT_CheckEqU64(t, GSCUiQuadSetVertex(&quad, 1, 1, (GM_Vec3){1.0f, 1.0f, 0.5f}), GSC_OK, "quad mold vertex");
    GT_CheckEqU64(t, GSCUiQuadGetVertex(&quad, 1, 1, &vertex), GSC_OK, "quad get molded vertex");
    GT_CheckEqF64(t, vertex.z, 0.5, 0.0001, "quad molded z");
    GSCUiQuadReset(&quad);
    GT_CheckEqU64(t, GSCUiQuadGetVertex(&quad, 1, 1, &vertex), GSC_OK, "quad reset vertex");
    GT_CheckEqF64(t, vertex.z, 0.0, 0.0001, "quad reset flat");
    GT_CheckEqU64(t, GSCUiQuadSetVertex(&quad, 2, 0, vertex), GSC_ERR_ARG, "quad vertex bounds");
    GT_CheckEqU64(t, GSCUiQuadInit(&quad, node, (GSCRect){0.0f, 0.0f, 1.0f, 1.0f}, 0), GSC_ERR_ARG, "quad zero segments");
    GT_CheckEqU64(t, GSCUiQuadInit(&quad, node, (GSCRect){0.0f, 0.0f, 1.0f, 1.0f}, 5), GSC_ERR_ARG, "quad segment limit");
    GT_Check(t, GSCUiQuadSpawn(&world, &d, 0, &quad) == GSC_INVALID_NODE && GSC_NodeCount(&world) == 1, "quad spawn rollback");
    GT_CheckEqU64(t, GSCUiQuadInit(&quad, node, (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f}, 4), GSC_OK, "quad max init");
    GT_CheckEqU64(t, GSCUiQuadVertexCount(&quad), 25, "quad max vertices");
    GT_CheckEqU64(t, GSCUiQuadTriangleCount(&quad), 32, "quad max triangles");
    GT_CheckEqU64(t, GSCUiQuadTriangle(&quad, 32, indices), GSC_ERR_ARG, "quad triangle limit");
    camera.eye = (GM_Vec3){0.0f, 0.0f, 5.0f};
    camera.target = (GM_Vec3){0.0f, 0.0f, 0.0f};
    camera.up = (GM_Vec3){0.0f, 1.0f, 0.0f};
    camera.fov_and_deg = 45.0f;
    camera.aspect = 1.0f;
    camera.near_z = 0.1f;
    camera.far_z = 100.0f;
    GT_CheckEqU64(t, GSCUiQuadInit(&quad, node, (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f}, 1), GSC_OK, "quad projection init");
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected, &count), GSC_OK, "quad project flat");
    GT_CheckEqU64(t, count, 4, "quad projected count");
    GT_Check(t, projected[0].in_frustum && projected[3].in_frustum, "quad flat in frustum");
    GT_CheckEqF64(t, (projected[0].screen_x + projected[3].screen_x) * 0.5, 50.0, 0.001, "quad projected center x");
    GT_CheckEqF64(t, (projected[0].screen_y + projected[3].screen_y) * 0.5, 50.0, 0.001, "quad projected center y");
    GT_CheckEqF64(t, projected[0].depth, 5.0, 0.001, "quad projected depth");
    transform = GSC_IdentityTransform();
    transform.pos.z = 1.0f;
    GT_CheckEqU64(t, GSC_SetLocal(&world, node, &transform), GSC_OK, "quad translate node");
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected, &count), GSC_OK, "quad project translated");
    GT_CheckEqF64(t, projected[0].depth, 4.0, 0.001, "quad node transform depth");
    transform = GSC_IdentityTransform();
    transform.rot = GM_QuatFromAxisAngle((GM_Vec3){1.0f, 0.0f, 0.0f}, 0.6f);
    GT_CheckEqU64(t, GSC_SetLocal(&world, node, &transform), GSC_OK, "quad tilt node");
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected, &count), GSC_OK, "quad project tilted");
    GT_Check(t, fabsf(projected[0].depth - projected[3].depth) > 0.01f, "quad tilt changes depth");
    transform = GSC_IdentityTransform();
    GT_CheckEqU64(t, GSC_SetLocal(&world, node, &transform), GSC_OK, "quad reset transform");
    GT_CheckEqU64(t, GSCUiQuadSetVertex(&quad, 0, 0, (GM_Vec3){-1.0f, -1.0f, 1.0f}), GSC_OK, "quad deform projection vertex");
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected, &count), GSC_OK, "quad project deformed");
    GT_CheckEqF64(t, projected[0].depth, 4.0, 0.001, "quad deformation depth");
    transform.pos.z = 10.0f;
    GT_CheckEqU64(t, GSC_SetLocal(&world, node, &transform), GSC_OK, "quad move behind camera");
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected, &count), GSC_OK, "quad project behind camera");
    GT_Check(t, !projected[0].in_frustum && !projected[3].in_frustum, "quad behind camera clipped");
    camera.fov_and_deg = 0.0f;
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected, &count), GSC_ERR_ARG, "quad invalid camera");
    camera.fov_and_deg = 45.0f;
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, NULL, &count), GSC_ERR_ARG, "quad null projection output");
    GT_CheckEqU64(t, GSCUiQuadInit(&quad, node, (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f}, 4), GSC_OK, "quad golden init");
    for (row = 0; row <= 4; row++) {
        for (col = 0; col <= 4; col++) {
            uint32_t index = row * 5 + col;
            float u = (float)col / 4.0f;
            float v = (float)row / 4.0f;
            quad.vertices[index].z = 0.4f * u * (1.0f - u) * v * (1.0f - v) * 4.0f;
        }
    }
    transform = GSC_IdentityTransform();
    transform.rot = GM_QuatFromAxisAngle((GM_Vec3){1.0f, 0.0f, 0.0f}, 0.45f);
    GT_CheckEqU64(t, GSC_SetLocal(&world, node, &transform), GSC_OK, "quad golden transform");
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected, &count), GSC_OK, "quad golden project");
    GT_CheckEqU64(t, GSCUiQuadProject(&world, &quad, &camera, 100, 100, projected2, &count), GSC_OK, "quad golden project repeat");
    GT_CheckBytes(t, projected, projected2, (size_t)count * sizeof *projected, "quad projection deterministic");
    GT_Golden(t, "golden/gscene_ui_projection.bin", projected, (size_t)count * sizeof *projected);
}

static void test_fuzz_and_golden(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId id;
    size_t size;
    GT_Fuzz(t, "gscene deterministic", 0x51c3u, 10000, fuzz_case, &world);
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "golden init");
    d = make_def("golden", GSC_INVALID_NODE);
    id = add_node(t, &world, &d);
    (void)id;
    size = GSC_SnapshotSize(&world);
    GT_CheckEqU64(t, GSC_Snapshot(&world, snapshot_data, size), GSC_OK, "golden snapshot");
    GT_Golden(t, "golden/gscene_snapshot.bin", snapshot_data, size);
}

static void test_budget(GTTester* t)
{
    GSCNodeDef d;
    GSCNodeId ids[32];
    uint32_t i;
    double start;
    GT_CheckEqU64(t, GSC_Init(&world, NULL), GSC_OK, "budget init");
    for (i = 0; i < 32; i++) {
        d = make_def(NULL, GSC_INVALID_NODE);
        d.local.pos.x = (float)i;
        ids[i] = add_node(t, &world, &d);
    }
    start = GT_NowMs();
    for (i = 0; i < 200; i++) {
        GSC_Tick(&world, 0.016, 0.016);
        (void)GSC_Render(&world, ids[i % 32], 64.0f, 64.0f, 1.0, 1.0);
    }
    {
        double elapsed = GT_NowMs() - start;
        printf("gscene budget: 200 frames (32 nodes) = %.6f ms (limit 100 ms)\n", elapsed);
        GT_Budget(t, "resolve/render/tick 200 frames", elapsed, 100.0);
    }
}

int main(void)
{
    GTTester* t = GT_New("gscene");
    int result;
    test_graph(t);
    test_cache_time(t);
    test_tracks(t);
    test_input(t);
    test_gestures(t);
    test_transitions(t);
    test_snapshot(t);
    test_prediction(t);
    test_api_edges(t);
    test_ui(t);
    test_fuzz_and_golden(t);
    test_budget(t);
    GT_Summary(t);
    result = GT_ExitCode(t);
    GT_Free(t);
    return result;
}

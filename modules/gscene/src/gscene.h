/* gscene — grafo de escena 2D/3D determinista para ProtoLab.
 *
 * Núcleo C99 sin malloc: el host posee GSCWorld y todos los pools son
 * estáticos. Transformers jerárquicos, dos relojes (shown/animation),
 * caché de render invalidable, tracks ATL-like, focus/eventos, transiciones,
 * snapshot/restore y predicción de assets mediante callbacks.
 */
#ifndef GSCENE_H
#define GSCENE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gmath.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GSCENE_VERSION "gscene v0.2.0"
#define GSC_MAX_NODES 256
#define GSC_MAX_TRACKS 128
#define GSC_MAX_KEYS 8
#define GSC_MAX_CACHE 512
#define GSC_MAX_REDRAW 256
#define GSC_MAX_TRANSITIONS 8
#define GSC_MAX_GESTURE_STROKES 16
#define GSC_MAX_PREDICT 128
#define GSC_MAX_NAME 31
#define GSC_UI_QUAD_MAX_SEGMENTS 4
#define GSC_UI_QUAD_MAX_VERTICES 25

typedef uint32_t GSCNodeId;
typedef uint32_t GSCTrackId;
typedef uint32_t GSCTransitionId;
#define GSC_INVALID_NODE 0u
#define GSC_INVALID_TRACK 0u
#define GSC_INVALID_TRANSITION 0u

typedef enum GSCResult {
    GSC_OK = 0,
    GSC_ERR_ARG = -1,
    GSC_ERR_FULL = -2,
    GSC_ERR_NOT_FOUND = -3,
    GSC_ERR_STATE = -4,
    GSC_ERR_CORRUPT = -5
} GSCResult;

typedef enum GSCNodeFlags {
    GSC_NODE_VISIBLE = 1u << 0,
    GSC_NODE_FOCUSABLE = 1u << 1,
    GSC_NODE_CLIPPING = 1u << 2,
    GSC_NODE_DRAGGABLE = 1u << 3
} GSCNodeFlags;

typedef struct GSCTransform {
    GM_Vec3 pos;       /* 2D: z=0 */
    GM_Quat rot;       /* 2D: rotación alrededor de Z */
    GM_Vec3 scale;     /* 2D: z=1 */
} GSCTransform;

typedef struct GSCRect {
    float x, y, w, h; /* rectángulo local para hit-testing 2D */
} GSCRect;

typedef enum GSCEventType {
    GSC_EVENT_POINTER_DOWN = 0,
    GSC_EVENT_POINTER_UP,
    GSC_EVENT_POINTER_MOVE,
    GSC_EVENT_ACTIVATE,
    GSC_EVENT_FOCUS_GAINED,
    GSC_EVENT_FOCUS_LOST
} GSCEventType;

typedef struct GSCWorld GSCWorld;
typedef bool (*GSCEventFn)(GSCWorld* w, GSCNodeId node, GSCEventType type,
                           float x, float y, void* userdata);

typedef struct GSCNodeDef {
    const char* name;             /* opcional; si se da, único y <= 31 bytes */
    GSCNodeId parent;             /* GSC_INVALID_NODE = raíz */
    GSCTransform local;
    GSCRect bounds;               /* caja local; w/h <= 0 = sin hit-box */
    uint32_t flags;               /* Visible se añade al crear; SetVisible permite ocultarlo */
    int32_t zorder;               /* mayor gana en pointer picking */
    uint32_t asset_id;            /* 0 = sin asset; invalidado por versión */
    GSCEventFn on_event;
    void* userdata;
} GSCNodeDef;

typedef struct GSCNode {
    bool used;
    uint32_t generation;
    char name[GSC_MAX_NAME + 1];
    GSCNodeId parent;
    GSCTransform local;
    GSCTransform world;
    GM_Mat4 local_matrix;
    GM_Mat4 world_matrix;
    GM_Mat4 inverse_world;
    GSCRect bounds;
    uint32_t flags;
    int32_t zorder;
    float alpha;
    uint32_t asset_id;
    uint32_t asset_version;
    uint64_t order;
    GSCEventFn on_event;
    void* userdata;
    double st_base, at_base;
    double st_offset, at_offset;
    double last_st, last_at;
    bool has_render_time;
    bool dirty;
    uint32_t revision;
} GSCNode;

typedef enum GSCTrackProperty {
    GSC_TRACK_POS_X = 0,
    GSC_TRACK_POS_Y,
    GSC_TRACK_POS_Z,
    GSC_TRACK_ROT,       /* quaternion xyzw */
    GSC_TRACK_SCALE_X,
    GSC_TRACK_SCALE_Y,
    GSC_TRACK_SCALE_Z,
    GSC_TRACK_ALPHA,
    GSC_TRACK_VISIBLE,
    GSC_TRACK_POS,
    GSC_TRACK_SCALE
} GSCTrackProperty;

typedef enum GSCInterp {
    GSC_INTERP_LINEAR = 0,
    GSC_INTERP_STEP,
    GSC_INTERP_SMOOTH,
    GSC_INTERP_EASE_IN,
    GSC_INTERP_EASE_OUT,
    GSC_INTERP_EASE_IN_OUT
} GSCInterp;

typedef struct GSCKey {
    double time;
    float value[4];       /* escalar en [0], vec3 en [0..2], quat en [0..3] */
    GSCInterp interp;     /* interrupción del segmento que termina en esta key */
} GSCKey;

typedef struct GSCTrackDef {
    GSCNodeId node;
    GSCTrackProperty property;
    const GSCKey* keys;
    uint32_t key_count;   /* 1..GSC_MAX_KEYS, tiempos estrictamente crecientes */
    int32_t repeats;      /* -1 infinito, 0 una vez, n>0 repeticiones extra */
    double time_scale;    /* 0 = pausa; negativo = ARG */
    bool replace;         /* sustituye tracks activos del mismo nodo/propiedad */
    bool from_current;    /* prepend key actual en t=0 al reemplazar */
} GSCTrackDef;

typedef struct GSCTrack {
    bool used, active, paused;
    uint32_t generation;
    GSCNodeId node;
    GSCTrackProperty property;
    uint32_t key_count;
    GSCKey keys[GSC_MAX_KEYS];
    double duration, elapsed;
    int32_t repeats;
    double time_scale;
} GSCTrack;

typedef struct GSCRRender {
    GSCNodeId node;
    uint32_t revision;
    float width, height;
    double st, at;             /* tiempos locales evaluados */
    GM_Mat4 world;
    uint64_t serial;
} GSCRRender;

typedef struct GSCCacheEntry {
    bool valid;
    GSCNodeId node;
    uint32_t node_generation;
    uint32_t revision;
    uint32_t asset_version;
    float width, height;
    double st_base, at_base;   /* base de caché, no tiempo local */
    GSCRRender render;
    uint64_t last_used;
} GSCCacheEntry;

typedef struct GSCRedraw {
    bool used;
    GSCNodeId node;
    double when;
} GSCRedraw;

typedef enum GSCTransitionType {
    GSC_TRANSITION_DISSOLVE = 0,
    GSC_TRANSITION_FADE,
    GSC_TRANSITION_MASK
} GSCTransitionType;

typedef struct GSCTransitionDef {
    GSCNodeId old_root;
    GSCNodeId new_root;
    GSCNodeId control;         /* solo MASK: alpha del control */
    GSCTransitionType type;
    double duration;
    GSCInterp warp;
    bool reverse;
} GSCTransitionDef;

typedef struct GSCTransition {
    bool used, active;
    uint32_t generation;
    GSCNodeId old_root, new_root, control;
    GSCTransitionType type;
    double duration, elapsed;
    GSCInterp warp;
    bool reverse;
} GSCTransition;

typedef struct GSCTransitionSample {
    bool active, events_enabled;
    float progress;
    float old_weight, new_weight;
    float mask;
} GSCTransitionSample;

typedef struct GSCUiQuad {
    GSCNodeId node;
    uint32_t segments;
    GSCRect bounds;
    GM_Vec3 vertices[GSC_UI_QUAD_MAX_VERTICES];
} GSCUiQuad;

typedef struct GSCUiCamera {
    GM_Vec3 eye, target, up;
    float fov_and_deg, aspect, near_z, far_z;
} GSCUiCamera;

typedef struct GSCUiProjectedVertex {
    GM_Vec4 clip;
    GM_Vec3 ndc;
    float screen_x, screen_y, depth;
    bool in_frustum;
} GSCUiProjectedVertex;

typedef enum GSCGestureDirection {
    GSC_GESTURE_UP = 0,
    GSC_GESTURE_UP_RIGHT,
    GSC_GESTURE_RIGHT,
    GSC_GESTURE_DOWN_RIGHT,
    GSC_GESTURE_DOWN,
    GSC_GESTURE_DOWN_LEFT,
    GSC_GESTURE_LEFT,
    GSC_GESTURE_UP_LEFT,
    GSC_GESTURE_NONE = 255
} GSCGestureDirection;

typedef struct GSCGestureResult {
    uint32_t count;
    uint8_t strokes[GSC_MAX_GESTURE_STROKES];
} GSCGestureResult;

typedef struct GSCStats {
    uint32_t nodes, tracks, cache_entries;
    uint32_t resolves, dirty_nodes;
    uint32_t cache_hits, cache_misses, cache_evictions;
    uint32_t invalidations, redraw_drops;
    uint32_t event_drops, transitions;
} GSCStats;

struct GSCWorld {
    uint32_t max_nodes, max_tracks, max_cache, max_transitions;
    uint32_t cache_cursor;
    uint64_t next_order;
    double st, at;             /* relojes mostrados y de animación */
    uint64_t serial;
    GSCNode nodes[GSC_MAX_NODES];
    GSCTrack tracks[GSC_MAX_TRACKS];
    GSCCacheEntry cache[GSC_MAX_CACHE];
    GSCRedraw redraw[GSC_MAX_REDRAW];
    GSCTransition transitions[GSC_MAX_TRANSITIONS];
    GSCNodeId focus, hover, pressed;
    bool pointer_was_down;
    float pointer_x, pointer_y;
    /* gestos */
    bool gesture_active;
    float gesture_x, gesture_y;
    float gesture_last_x, gesture_last_y;
    float gesture_current_length;
    int gesture_current_direction;
    GSCGestureResult gesture_result;
    float gesture_min_component, gesture_min_stroke;
    /* predicción */
    uint32_t predict_assets[GSC_MAX_PREDICT];
    uint32_t predict_count;
    GSCStats stats;
    GSCResult last_error;
};

typedef struct GSCConfig {
    uint32_t max_nodes;       /* 0 = GSC_MAX_NODES */
    uint32_t max_tracks;      /* 0 = GSC_MAX_TRACKS */
    uint32_t max_cache;       /* 0 = GSC_MAX_CACHE */
    uint32_t max_transitions; /* 0 = GSC_MAX_TRANSITIONS */
    float gesture_min_component; /* 0 = 24 px */
    float gesture_min_stroke;    /* 0 = 48 px */
} GSCConfig;

/* Ciclo de vida: GSCWorld es del host; Init no allocate ni libera. */
GSCResult GSC_Init(GSCWorld* w, const GSCConfig* cfg);
void GSC_Shutdown(GSCWorld* w);
GSCResult GSC_GetError(const GSCWorld* w);
const GSCStats* GSC_GetStats(const GSCWorld* w);

/* IDs con generación: un ID viejo nunca valida un slot reutilizado. */
GSCNodeId GSC_AddNode(GSCWorld* w, const GSCNodeDef* def);
GSCResult GSC_DestroyNode(GSCWorld* w, GSCNodeId id);
bool GSC_NodeAlive(const GSCWorld* w, GSCNodeId id);
uint32_t GSC_NodeCount(const GSCWorld* w);
GSCNodeId GSC_NodeAt(const GSCWorld* w, uint32_t index);
const char* GSC_NodeName(const GSCWorld* w, GSCNodeId id);
GSCNodeId GSC_NodeParent(const GSCWorld* w, GSCNodeId id);

GSCTransform GSC_IdentityTransform(void);
GSCTransform GSC_Transform2D(float x, float y, float rot_z, float scale_xy);
GSCResult GSC_SetLocal(GSCWorld* w, GSCNodeId id, const GSCTransform* t);
GSCResult GSC_GetLocal(const GSCWorld* w, GSCNodeId id, GSCTransform* out);
GSCResult GSC_GetWorld(const GSCWorld* w, GSCNodeId id, GSCTransform* out);
GSCResult GSC_GetWorldMatrix(const GSCWorld* w, GSCNodeId id, GM_Mat4* out);
GSCResult GSC_GetInverseWorld(const GSCWorld* w, GSCNodeId id, GM_Mat4* out);
GSCResult GSC_SetVisible(GSCWorld* w, GSCNodeId id, bool visible);
GSCResult GSC_SetFocusable(GSCWorld* w, GSCNodeId id, bool focusable);
GSCResult GSC_SetBounds(GSCWorld* w, GSCNodeId id, GSCRect bounds);
GSCResult GSC_SetAlpha(GSCWorld* w, GSCNodeId id, float alpha);
GSCResult GSC_SetAsset(GSCWorld* w, GSCNodeId id, uint32_t asset_id,
                       uint32_t asset_version);
GSCResult GSC_Resolve(GSCWorld* w); /* padres antes que hijos, una pasada */

/* Dos relojes: dtShown gobierna transiciones/redraw; dtAnim gobierna tracks. */
void GSC_Tick(GSCWorld* w, double dt_shown, double dt_anim);
double GSC_ShownTime(const GSCWorld* w);
double GSC_AnimTime(const GSCWorld* w);
GSCResult GSC_ShowNode(GSCWorld* w, GSCNodeId id, double st, double at);

/* Caché de render: misma node+dimensiones+bases+revisión = mismo entry. */
const GSCRRender* GSC_Render(GSCWorld* w, GSCNodeId id, float width,
                             float height, double st, double at);
GSCResult GSC_Invalidate(GSCWorld* w, GSCNodeId id);
GSCResult GSC_InvalidateAsset(GSCWorld* w, uint32_t asset_id,
                              uint32_t new_version);
GSCResult GSC_Redraw(GSCWorld* w, GSCNodeId id, double delay);
uint32_t GSC_PopRedraw(GSCWorld* w, GSCNodeId* out, uint32_t cap);

/* Tracks ATL-like: keys copiadas; evaluate inmediato y en GSC_Tick. */
GSCTrackId GSC_AddTrack(GSCWorld* w, const GSCTrackDef* def);
GSCResult GSC_StopTrack(GSCWorld* w, GSCTrackId id);
GSCResult GSC_PauseTrack(GSCWorld* w, GSCTrackId id, bool paused);
GSCResult GSC_SeekTrack(GSCWorld* w, GSCTrackId id, double time);
bool GSC_TrackActive(const GSCWorld* w, GSCTrackId id);
GSCResult GSC_TrackValue(const GSCWorld* w, GSCTrackId id, float out[4]);

/* Fokus y eventos: picking inverso z-order y coordenadas locales. */
GSCNodeId GSC_Pick2D(GSCWorld* w, float x, float y);
GSCNodeId GSC_PickRay(GSCWorld* w, const GM_Ray* ray);
bool GSC_SendEvent(GSCWorld* w, GSCNodeId id, GSCEventType type,
                   float x, float y);
GSCNodeId GSC_Pointer(GSCWorld* w, float x, float y, bool pressed);
GSCResult GSC_SetFocus(GSCWorld* w, GSCNodeId id);
GSCNodeId GSC_GetFocus(const GSCWorld* w);
GSCResult GSC_FocusOrdered(GSCWorld* w, int delta);
GSCResult GSC_FocusNearest(GSCWorld* w, float dx, float dy);

/* Gestos de 8 direcciones, umbrales en píxeles. */
void GSC_GestureStart(GSCWorld* w, float x, float y);
void GSC_GesturePoint(GSCWorld* w, float x, float y);
GSCResult GSC_GestureFinish(GSCWorld* w, GSCGestureResult* out);
void GSC_GestureCancel(GSCWorld* w);

/* Transiciones old/new: el backend consume pesos y render de ambos roots. */
GSCTransitionId GSC_StartTransition(GSCWorld* w, const GSCTransitionDef* def);
GSCResult GSC_StopTransition(GSCWorld* w, GSCTransitionId id);
GSCResult GSC_TransitionSample(const GSCWorld* w, GSCTransitionId id,
                               GSCTransitionSample* out);
GSCResult GSC_TransitionRender(GSCWorld* w, GSCTransitionId id,
                               float width, float height,
                               const GSCRRender** old_render,
                               const GSCRRender** new_render);

/* Snapshot de estado vivo (no de definiciones/callbacks): bytes deterministas. */
size_t GSC_SnapshotSize(const GSCWorld* w);
GSCResult GSC_Snapshot(const GSCWorld* w, uint8_t* out, size_t cap);
GSCResult GSC_Restore(GSCWorld* w, const uint8_t* data, size_t len);

/* Predicción dedupe por asset; el host conecta el callback a gassets/gstream. */
typedef void (*GSCPredictFn)(uint32_t asset_id, void* userdata);
uint32_t GSC_Predict(GSCWorld* w, GSCPredictFn fn, void* userdata);

GSCResult GSCUiQuadInit(GSCUiQuad* quad, GSCNodeId node, GSCRect bounds,
                        uint32_t segments);
GSCNodeId GSCUiQuadSpawn(GSCWorld* w, const GSCNodeDef* def, uint32_t segments,
                         GSCUiQuad* quad);
GSCResult GSCUiQuadSetVertex(GSCUiQuad* quad, uint32_t col, uint32_t row,
                             GM_Vec3 position);
GSCResult GSCUiQuadGetVertex(const GSCUiQuad* quad, uint32_t col, uint32_t row,
                             GM_Vec3* out);
void GSCUiQuadReset(GSCUiQuad* quad);
uint32_t GSCUiQuadVertexCount(const GSCUiQuad* quad);
uint32_t GSCUiQuadTriangleCount(const GSCUiQuad* quad);
GSCResult GSCUiQuadTriangle(const GSCUiQuad* quad, uint32_t triangle,
                            uint32_t indices[3]);
GSCResult GSCUiQuadProject(const GSCWorld* w, const GSCUiQuad* quad,
                           const GSCUiCamera* camera, uint32_t width,
                           uint32_t height, GSCUiProjectedVertex* out,
                           uint32_t* count);

#ifdef __cplusplus
}
#endif

#endif /* GSCENE_H */

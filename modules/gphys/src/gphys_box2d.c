/* gphys_box2d.c — fachada del vendor Box2D (nada del vendor se expone). */
#include "gphys_box2d.h"

#include <box2d/box2d.h>

#include <math.h>
#include <stdlib.h>

struct GPB_World {
    b2WorldId world;
    b2BodyId  bodies[GPB_MAX_BODIES];
    int       count;
};

GPB_World* GPB_Create(float gravityY) {
    if (!isfinite(gravityY)) return NULL;
    GPB_World* w = (GPB_World*)malloc(sizeof *w);
    if (!w) return NULL;
    w->count = 0;

    b2WorldDef def = b2DefaultWorldDef();
    def.gravity.x = 0.0f;
    def.gravity.y = gravityY;
    w->world = b2CreateWorld(&def);
    return w;
}

static int register_item(GPB_World* w, b2BodyId body) {
    if (!w || w->count >= GPB_MAX_BODIES) return -1;
    w->bodies[w->count] = body;
    return w->count++;
}

static bool valid(const GPB_World* w, int body) {
    return w && body >= 0 && body < w->count;
}

int GPB_Box(GPB_World* w, float x, float y, float hx, float hy, float density) {
    if (!w || !(hx > 0.0f) || !(hy > 0.0f) || !(density > 0.0f)) return -1;
    if (!isfinite(x) || !isfinite(y) || !isfinite(hx) || !isfinite(hy)) return -1;

    b2BodyDef bd = b2DefaultBodyDef();
    bd.type = b2_dynamicBody;
    bd.position.x = x;
    bd.position.y = y;
    b2BodyId body = b2CreateBody(w->world, &bd);

    b2Polygon box = b2MakeBox(hx, hy);
    b2ShapeDef sd = b2DefaultShapeDef();
    sd.density = density;
    sd.material.friction = 0.6f;
    b2CreatePolygonShape(body, &sd, &box);
    return register_item(w, body);
}

int GPB_Plane(GPB_World* w, float y) {
    if (!w || !isfinite(y)) return -1;

    b2BodyDef bd = b2DefaultBodyDef();
    bd.type = b2_staticBody;
    bd.position.x = 0.0f;
    bd.position.y = y - 0.5f; /* la mitad inferior enterrada: superficie en y */
    b2BodyId body = b2CreateBody(w->world, &bd);

    b2Polygon box = b2MakeBox(1000.0f, 0.5f);
    b2ShapeDef sd = b2DefaultShapeDef();
    sd.material.friction = 0.9f;
    b2CreatePolygonShape(body, &sd, &box);
    return register_item(w, body);
}

void GPB_Step(GPB_World* w, float dt) {
    if (!w || !(dt > 0.0f) || !isfinite(dt)) return;
    b2World_Step(w->world, dt, 4);
}

bool GPB_GetTransform(const GPB_World* w, int body,
                      float* x, float* y, float* angle) {
    if (!valid(w, body)) return false;
    b2Vec2 p = b2Body_GetPosition(w->bodies[body]);
    b2Rot r = b2Body_GetRotation(w->bodies[body]);
    if (x) *x = p.x;
    if (y) *y = p.y;
    if (angle) *angle = atan2f(r.s, r.c);
    return true;
}

bool GPB_GetVelocity(const GPB_World* w, int body, float* vx, float* vy) {
    if (!valid(w, body)) return false;
    b2Vec2 v = b2Body_GetLinearVelocity(w->bodies[body]);
    if (vx) *vx = v.x;
    if (vy) *vy = v.y;
    return true;
}

void GPB_Destroy(GPB_World* w) {
    if (!w) return;
    b2DestroyWorld(w->world);
    free(w);
}

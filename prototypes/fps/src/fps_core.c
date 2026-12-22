/* fps_core.c — núcleo headless del FPS (B-F1)
 *
 * Determinista: sin rand, sin relojes, float puro, dt fijo 1/60 inyectado.
 * El stub de colisión 3D se reemplaza por gphys cuando llegue (buzón).
 */
#include "fps_core.h"
#include "../stubs/fps_collide3d_stub.h"

#include <math.h>

#define DT (1.0f / 60.0f)

void fps_map_clear(FpsMap *m) { m->count = 0; }

int fps_map_add(FpsMap *m, float x, float y, float z,
                float hx, float hy, float hz) {
    if (m->count >= FPS_MAX_BOXES) return -1;
    m->boxes[m->count] = (FpsBox){ x, y, z, hx, hy, hz };
    return m->count++;
}

void fps_stats_init(FpsStats *st) {
    st->health = 100; st->armor = 100; st->kills = 0; st->alive = true;
    st->invulnerability_time = 0.0f;
}

void fps_player_init(FpsPlayer *p, float x, float z) {
    p->x = x; p->y = 0.0f; p->z = z;
    p->vx = p->vy = p->vz = 0.0f;
    p->yaw = 0.0f; p->pitch = 0.0f;
    p->height = FPS_STAND_HEIGHT;
    p->eye = FPS_STAND_EYE;
    p->grounded = true; p->crouching = false; p->sprinting = false;
    p->lean = 0.0f;
    p->bob_phase = 0.0f; p->bob_amp = 0.0f;
    p->px = p->x; p->py = p->y; p->pz = p->z; p->peye = p->eye; p->plean = 0.0f;
    p->pbob_phase = 0.0f; p->pbob_amp = 0.0f;
}

float fps_player_update(FpsPlayer *p, const FpsMap *map, const FpsInput *in,
                        FpsStats *st, float dt) {
    float damage = 0.0f;
    /* interpolación: guarda el estado previo */
    p->px = p->x; p->py = p->y; p->pz = p->z; p->peye = p->eye; p->plean = p->lean;
    p->pbob_phase = p->bob_phase; p->pbob_amp = p->bob_amp;

    /* mirada: ratón (acumulado del frame) */
    p->yaw   -= in->mdx * FPS_MOUSE_SENS;
    p->pitch -= in->mdy * FPS_MOUSE_SENS;
    if (p->pitch > 1.5533f) p->pitch = 1.5533f;   /* ~89 grados */
    if (p->pitch < -1.5533f) p->pitch = -1.5533f;
    /* yaw en rango (-PI, PI] para estabilidad numérica */
    if (p->yaw > 3.14159265f) p->yaw -= 6.28318531f;
    if (p->yaw < -3.14159265f) p->yaw += 6.28318531f;

    /* agacharse: altura + velocidad */
    bool want_crouch = in->crouch;
    if (want_crouch && !p->crouching) {
        p->crouching = true;
        p->height = FPS_CROUCH_HEIGHT;
    } else if (!want_crouch && p->crouching) {
        /* solo levantarse si hay sitio (nadie encima con la altura plena) */
        bool sitio = true;
        float y_test = p->y, vy_test = p->vy, x_test = p->x, z_test = p->z;
        p->height = FPS_STAND_HEIGHT;
        p->vy = 0.0f;
        for (int i = 0; i < map->count; i++) {
            const FpsBox *b = &map->boxes[i];
            if ((x_test + FPS_PLAYER_RADIUS > b->x - b->hx) &&
                (x_test - FPS_PLAYER_RADIUS < b->x + b->hx) &&
                (y_test + p->height > b->y - b->hy) &&
                (y_test < b->y + b->hy) &&
                (z_test + FPS_PLAYER_RADIUS > b->z - b->hz) &&
                (z_test - FPS_PLAYER_RADIUS < b->z + b->hz)) {
                sitio = false;
                break;
            }
        }
        if (sitio) p->crouching = false;
        else p->height = FPS_CROUCH_HEIGHT;
        p->vy = vy_test;
        (void)y_test; (void)x_test; (void)z_test;
    }

    float max_speed = FPS_WALK_SPEED;
    if (p->crouching) max_speed = FPS_CROUCH_SPEED;
    else if (in->sprint) max_speed = FPS_SPRINT_SPEED;
    p->sprinting = in->sprint && !p->crouching;

    /* dirección deseada en mundo (forward = -Z con yaw 0, convención raylib):
     * forward = (-sin yaw, -cos yaw), right = (cos yaw, -sin yaw) */
    float sin_yaw = sinf(p->yaw), cos_y = cosf(p->yaw);
    float wx = in->move_x * cos_y - in->move_z * sin_yaw;
    float wz = -(in->move_x * sin_yaw + in->move_z * cos_y);
    float len = sqrtf(wx * wx + wz * wz);
    if (len > 1.0f) { wx /= len; wz /= len; }

    /* aceleración: suelo con fricción estilo quake ligero, aire reducido */
    float accel = p->grounded ? FPS_ACCEL_GROUND : FPS_ACCEL_AIR;
    p->vx += wx * accel * dt;
    p->vz += wz * accel * dt;

    if (p->grounded) {
        float fr = FPS_FRICTION * dt;
        p->vx -= p->vx * fr; p->vz -= p->vz * fr;
        if (fabsf(p->vx) < 0.01f) p->vx = 0.0f;
        if (fabsf(p->vz) < 0.01f) p->vz = 0.0f;
    }

    /* clamp a la velocidad máxima (mantiene determinismo simple);
     * B-F42: vel_mult del input escala ese máximo (peso del arma) */
    float vmax = max_speed * (in->vel_mult > 0.0f ? in->vel_mult : 1.0f);
    float sp = sqrtf(p->vx * p->vx + p->vz * p->vz);
    if (sp > vmax) {
        p->vx = p->vx * vmax / sp;
        p->vz = p->vz * vmax / sp;
    }

    /* salto */
    if (in->jump && p->grounded) {
        p->vy = FPS_JUMP_VEL;
        p->grounded = false;
    }

    /* gravedad */
    p->vy -= FPS_GRAVITY * dt;
    if (p->vy < -40.0f) p->vy = -40.0f;

    /* colisión + integración (stub gphys-3D) */
    float vy_impacto = p->vy;
    bool  estaba_aire = !p->grounded;
    p->grounded = fps_stub_resolve(p, map, dt);

    /* daño de caída (B-F4): impacto sobre 12 m/s, la armadura absorbe 50% */
    if (p->grounded && estaba_aire && vy_impacto < -12.0f && st && st->alive) {
        damage = (-vy_impacto - 12.0f) * 6.0f;
        int absorbe = (int)(damage * 0.5f);
        if (absorbe > st->armor) absorbe = st->armor;
        st->armor -= absorbe;
        st->health -= (int)(damage - absorbe);
        if (st->health <= 0) { st->health = 0; st->alive = false; }
    }

    /* ronda 6: proteccion de spawn (cuenta atras) */
    if (st && st->invulnerability_time > 0.0f) st->invulnerability_time -= dt;

    /* altura de ojos suavizada */
    float eye_target = p->crouching ? FPS_CROUCH_EYE : FPS_STAND_EYE;
    p->eye += (eye_target - p->eye) * (FPS_EYE_LERP * dt);

    /* lean/bordeo (B-F8): inclinarse hacia -1/0/+1 a velocidad fija */
    float lean_obj = in->lean > 0 ? 1.0f : (in->lean < 0 ? -1.0f : 0.0f);
    float lean_step = FPS_LEAN_VEL * dt;
    if (p->lean < lean_obj) p->lean += (lean_obj - p->lean < lean_step) ? lean_obj - p->lean : lean_step;
    else if (p->lean > lean_obj) p->lean -= (p->lean - lean_obj < lean_step) ? p->lean - lean_obj : lean_step;

    /* head-bob (B-F9): fase por metro recorrido en suelo, amplitud suavizada */
    float hvel = sqrtf(p->vx * p->vx + p->vz * p->vz);
    if (p->grounded) p->bob_phase += hvel * FPS_BOB_RATE * dt;
    float bob_obj = p->grounded ? (hvel / FPS_WALK_SPEED) : 0.0f;
    if (bob_obj > 1.5f) bob_obj = 1.5f;
    p->bob_amp += (bob_obj - p->bob_amp) * (FPS_BOB_LERP * dt);
    return damage;
}

void fps_player_render_pose(const FpsPlayer *p, float alpha,
                            float *ex, float *ey, float *ez,
                            float *yaw, float *pitch) {
    *ex = p->px + (p->x - p->px) * alpha;
    *ey = p->py + (p->y - p->py) * alpha + (p->peye + (p->eye - p->peye) * alpha);
    *ez = p->pz + (p->z - p->pz) * alpha;
    *yaw = p->yaw;
    *pitch = p->pitch;
}

float fps_player_render_lean(const FpsPlayer *p, float alpha) {
    return p->plean + (p->lean - p->plean) * alpha;
}

float fps_player_render_bob(const FpsPlayer *p, float alpha) {
    float phase = p->pbob_phase + (p->bob_phase - p->pbob_phase) * alpha;
    float amp = p->pbob_amp + (p->bob_amp - p->pbob_amp) * alpha;
    return sinf(phase) * FPS_BOB_AMP * amp;
}

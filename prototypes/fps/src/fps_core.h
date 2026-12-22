/* fps_core.h — núcleo headless del FPS (B-F1): jugador + movimiento + colisión
 *
 * C99 puro, determinista, sin raylib, sin malloc. La capa raylib (demo_fps.c)
 * solo dibuja y bombea entrada; TODO el estado del juego vive aquí y corre
 * dentro del update de la fachada gmotor (paso fijo 60 Hz).
 *
 * Colisión 3D: STUB local (stubs/fps_collide3d_stub.h) mientras llega la
 * capacidad gphys-3D pedida por el buzón (colisión AABB 3D + raycast 3D).
 */
#ifndef FPS_CORE_H
#define FPS_CORE_H

#include <stdbool.h>
#include <stdint.h>

#define FPS_VERSION "fps B-F1 v0.1.0"

/* Tuneo de movimiento (unidades = metros, estilo CS moderno) */
#define FPS_WALK_SPEED    4.6f
#define FPS_SPRINT_SPEED  7.0f
#define FPS_CROUCH_SPEED  2.5f
#define FPS_ACCEL_GROUND  60.0f
#define FPS_ACCEL_AIR     8.0f
#define FPS_FRICTION      8.0f
#define FPS_JUMP_VEL      6.4f
#define FPS_GRAVITY       19.6f
#define FPS_STEP_HEIGHT   0.55f

#define FPS_STAND_HEIGHT  1.80f
#define FPS_CROUCH_HEIGHT 1.20f
#define FPS_STAND_EYE     1.62f
#define FPS_CROUCH_EYE    1.05f
#define FPS_PLAYER_RADIUS 0.35f
#define FPS_EYE_LERP      12.0f  /* suavizado de altura de ojos al agacharse */

/* lean/bordeo (B-F8): desplazar la cabeza sin mover el cuerpo */
#define FPS_LEAN_DIST     0.40f  /* desplazamiento lateral de los ojos */
#define FPS_LEAN_VEL      5.0f   /* velocidad de inclinacion (0..1 por segundo) */
#define FPS_LEAN_TILT     0.176f /* inclinacion de camara (tan 10 grados) */

/* pulido de camara (B-F9) */
#define FPS_BOB_RATE      5.5f   /* radianes de fase por metro recorrido */
#define FPS_BOB_AMP       0.035f /* amplitud maxima de head-bob (metros) */
#define FPS_BOB_LERP      8.0f   /* suavizado de amplitud */

#define FPS_MAX_BOXES 256

typedef struct FpsBox {
    float x, y, z;        /* centro */
    float hx, hy, hz;     /* semi-extensiones */
} FpsBox;

typedef struct FpsMap {
    FpsBox boxes[FPS_MAX_BOXES];
    int    count;
} FpsMap;

typedef struct FpsPlayer {
    float x, y, z;        /* y = pies */
    float vx, vy, vz;
    float yaw, pitch;     /* radianes */
    float height;
    float eye;            /* altura de ojos suavizada */
    bool  grounded, crouching, sprinting;
    float lean;           /* -1 (izquierda) .. 1 (derecha), B-F8 */
    float bob_phase;      /* fase del head-bob (rad), B-F9 */
    float bob_amp;        /* amplitud suavizada 0..1.5, B-F9 */

    /* estado del frame anterior para interpolación de render (alpha) */
    float px, py, pz;
    float peye;
    float plean;
    float pbob_phase, pbob_amp;
} FpsPlayer;

/* entrada del frame (la capa raylib la arma desde ginput) */
typedef struct FpsInput {
    float move_x, move_z;  /* -1..1 en ejes locales (strafe, forward) */
    bool  jump, sprint, crouch;
    float mdx, mdy;        /* delta de ratón en píxeles */
    /* B-F2: combate */
    bool  fire;            /* disparo mantenido (edge lo decide el núcleo) */
    bool  ads;             /* apuntar (botón derecho mantenido) */
    bool  reload;          /* pedir recarga (edge) */
    bool  change_weapon;    /* true = aplicar quiero_arma este paso */
    int   want_weapon;     /* FpsWeaponId cuando cambiar_arma */
    /* B-F6: granada */
    bool  grenade;         /* pedir lanzamiento (edge) */
    float vel_mult;        /* B-F42: multiplicador de velocidad máx (0=1.0) */
    /* B-F8: lean/bordeo */
    int   lean;            /* -1 izquierda, 0 nada, 1 derecha (mantenido) */
} FpsInput;

/* ---- B-F2: armas hitscan --------------------------------------------- */

typedef enum {
    FPS_W_PISTOL = 0, FPS_W_RIFLE, FPS_W_SMG, FPS_W_SNIPER,
    FPS_W_SHOTGUN, FPS_W_LMG, FPS_W_KNIFE, FPS_W_COUNT
} FpsWeaponId;

#define FPS_MAX_PATTERN 16

typedef struct FpsWeaponDef {
    const char *name;
    float damage;                      /* por bala */
    float fire_rate;                  /* disparos por segundo */
    float spread_base;               /* rad, quieto */
    float spread_move;               /* rad añadidos a velocidad plena */
    float spread_air;                /* rad añadidos en el aire */
    float reload;                   /* s */
    int   magazine, reserve_max;
    float range;                   /* m */
    bool  automatic, melee;
    float ads_fov;         /* FOV en ADS (grados verticales) */
    float ads_spread;      /* multiplicador de spread en ADS pleno */
    float ads_vel;         /* transición 0..1 por segundo */
    int   pattern_n;                  /* pasos del patrón de retroceso */
    float pattern[FPS_MAX_PATTERN][2]; /* (pitch, yaw) en rad por bala */
    float recovery;                 /* rad/s de recuperación de vista */
    int   pellets;                /* B-F7: balas por disparo (0 = 1) */
} FpsWeaponDef;

typedef struct FpsWeapon {
    int   ammo, reserve;
    float cooldown, reloading;      /* s restantes; 0 = inactivo */
    int   pattern_step;
    float rec_pitch, rec_yaw;        /* retroceso pendiente de recuperar */
} FpsWeapon;

typedef struct FpsTarget {
    float x, y, z, hx, hy, hz;       /* AABB */
    int   hp;
    bool  alive;
} FpsTarget;

#define FPS_MAX_TARGETS 16

typedef struct FpsTargetSet {
    FpsTarget targets[FPS_MAX_TARGETS];
    int       count;
    int       n_static_entities;    /* targets[0..n_estaticos) = galería; el resto, bots */
    uint32_t  rng_bots;       /* jitter de disparo de los bots (determinista) */
} FpsTargetSet;

typedef struct FpsHitEvent {
    bool  impact, target_hit;
    float point[3], normal[3];
    int   target_id;                 /* -1 si pared */
    float damage;
} FpsHitEvent;

typedef struct FpsCombat {
    FpsWeapon weapons[FPS_W_COUNT];
    int       actual;
    bool      fire_prev, reload_prev;
    uint32_t  rng;                   /* LCG determinista del spread */
    float     ads_progress;          /* 0..1 transición ADS (B-F3) */
} FpsCombat;

/* B-F4: vida/armadura/marcador (HUD) */
typedef struct FpsStats {
    int  health, armor;             /* 0..100 */
    int  kills;
    bool alive;
    /* ronda 6 (feedback admin): proteccion de spawn — mientras > 0, los
     * bots y las granadas NO hacen dano al jugador */
    float invulnerability_time;
} FpsStats;

/* ---- B-F6: granadas (STUB: espera gphys-3D, proyectiles balísticos) ---- */

#define FPS_MAX_GRENADES 8
#define FPS_GRENADE_DAMAGE 90.0f    /* a bocajarro */
#define FPS_GRENADE_RADIUS 5.0f    /* radio de daño (m) */
#define FPS_GRENADE_FUSE 1.8f    /* s desde el lanzamiento */
#define FPS_GRENADE_BOUNCE 0.45f  /* restitución al rebotar */
#define FPS_GRENADE_RADIUS_PHYSICAL 0.09f
#define FPS_GRENADE_RESERVE 3
#define FPS_GRENADE_CD 0.8f       /* s entre lanzamientos */

typedef struct FpsGrenade {
    bool  active;
    float x, y, z;
    float vx, vy, vz;
    float fuse;                  /* s restantes */
} FpsGrenade;

typedef struct FpsGrenades {
    FpsGrenade g[FPS_MAX_GRENADES];
    int   count;                  /* granadas activas */
    int   reserve;                /* granadas del jugador */
    int   pending_bounces;           /* B-F29: rebotes sonoros pendientes */
    float cd;                     /* cooldown de lanzamiento (s) */
    float boom[3];                /* centro de la última explosión de ESTE paso */
    bool  exploded;                /* hubo explosión en ESTE paso */
} FpsGrenades;

void fps_grenades_init(FpsGrenades *gs);
/* lanza desde los ojos del jugador en la dirección de la vista.
 * false si no hay reserva, cooldown o hueco. */
bool fps_grenade_launch(FpsGrenades *gs, const FpsPlayer *p);
/* un paso fijo: integra el arco, rebota contra el mapa, quema la mecha y
 * al explotar aplica daño por área (blancos y jugador). Devuelve el daño
 * recibido por el JUGADOR en este paso (0 si no). */
float fps_grenades_update(FpsGrenades *gs, const FpsMap *map,
                          FpsTargetSet *target_set, FpsStats *st, const FpsPlayer *p,
                          float dt);

const FpsWeaponDef *fps_weapon_def(int id);
void fps_weapons_init(FpsCombat *c);
void fps_target_set_init(FpsTargetSet *r);    /* blancos de la galería de tiro */
/* un paso fijo: cambia arma, recarga, dispara (semi/auto), retroceso,
 * recuperación y Spread total = base + move·v + air. Devuelve hit del
 * disparo de ESTE paso (golpe=false si no disparó). */
FpsHitEvent fps_combat_update(FpsCombat *c, FpsPlayer *p, const FpsMap *map,
                              FpsTargetSet *target_set, FpsStats *st,
                              const FpsInput *in, float dt);
/* spread total actual del arma (rad) — consultable para HUD/tests */
float fps_spread_total(const FpsCombat *c, const FpsPlayer *p);

void fps_map_clear(FpsMap *m);
int  fps_map_add(FpsMap *m, float x, float y, float z,
                 float hx, float hy, float hz);

void fps_player_init(FpsPlayer *p, float x, float z);

void fps_stats_init(FpsStats *st);

/* un paso fijo de dt (60 Hz); gira, acelera, fricciona, integra y resuelve.
 * Devuelve el daño de caída de ESTE paso (0.0 si no hubo); st puede ser NULL. */
float fps_player_update(FpsPlayer *p, const FpsMap *map, const FpsInput *in,
                        FpsStats *st, float dt);

/* ojos interpolados para el render (alpha 0..1) */
void fps_player_render_pose(const FpsPlayer *p, float alpha,
                            float *ex, float *ey, float *ez,
                            float *yaw, float *pitch);

/* lean interpolado para el render (alpha 0..1), -1..1 (B-F8) */
float fps_player_render_lean(const FpsPlayer *p, float alpha);

/* offset vertical de head-bob para el render (alpha 0..1), metros (B-F9) */
float fps_player_render_bob(const FpsPlayer *p, float alpha);

/* sensibilidad de ratón (rad por píxel) */
#define FPS_MOUSE_SENS 0.0022f

#endif

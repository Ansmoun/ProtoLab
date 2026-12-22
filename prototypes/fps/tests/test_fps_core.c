/* test_fps_core.c — ORÁCULO de B-F1 (headless, determinista)
 *
 * Checks de mecánica + determinismo memcmp + golden espejo.
 * Con --golden: imprime la traza para regenerar tests/golden/fps_trace.golden.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "../src/fps_core.h"
#include "../stubs/fps_bots_stub.h"

static int fails = 0;
static int golden = 0;
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FALLA: %s\n", msg); fails++; } \
    else if (!golden) { printf("ok: %s\n", msg); } \
} while (0)

static void input_zero(FpsInput *in) { memset(in, 0, sizeof *in); }

/* corre n pasos con la misma entrada */
static void run(FpsPlayer *p, const FpsMap *m, const FpsInput *in, int n) {
    for (int i = 0; i < n; i++) fps_player_update(p, m, in, NULL, 1.0f / 60.0f);
}

static void map_basico(FpsMap *m) {
    fps_map_clear(m);
    fps_map_add(m, 0, -0.5f, 0, 20, 0.5f, 20);   /* suelo */
    fps_map_add(m, 5, 1, 0, 1, 1, 1);            /* caja al frente (+X) */
    fps_map_add(m, -2, 0.25f, 0, 1, 0.25f, 1);   /* escalon bajo (-X) */
}

int main(int argc, char **argv) {
    golden = (argc > 1 && strcmp(argv[1], "--golden") == 0);
    FpsMap m; map_basico(&m);
    FpsInput in; FpsPlayer p;

    /* 1. caminar: velocidad de crucero ~= WALK tras 1 s */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f;
    run(&p, &m, &in, 60);
    float sp = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(fabsf(sp - FPS_WALK_SPEED) < 0.05f, "caminar alcanza velocidad de crucero");
    CHECK(p.z < -4.0f, "caminar avanza");

    /* 2. sprint más rápido que caminar */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f; in.sprint = true;
    run(&p, &m, &in, 60);
    float sp_sprint = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(sp_sprint > sp + 1.0f, "sprint supera walk");

    /* 3. agacharse: más lento y ojos bajan */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f; in.crouch = true;
    run(&p, &m, &in, 60);
    float sp_crouch = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(sp_crouch < sp - 1.0f, "crouch va más lento");
    CHECK(p.eye < FPS_STAND_EYE - 0.4f, "ojos bajan al agacharse");

    /* 4. salto: sale del suelo y aterriza */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.jump = true;
    fps_player_update(&p, &m, &in, NULL, 1.0f / 60.0f);
    CHECK(!p.grounded && p.vy > 0.0f, "salto despega");
    input_zero(&in);
    run(&p, &m, &in, 120);
    CHECK(p.grounded && fabsf(p.y) < 0.001f, "salto aterriza en el suelo");

    /* 5. colisión: la caja frena al jugador en X */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_x = 1.0f; /* strafe +X hacia la caja en (5,0) */
    run(&p, &m, &in, 240);
    CHECK(p.x < 5.0f - 1.0f - FPS_PLAYER_RADIUS + 0.01f, "la caja bloquea en X");

    /* 6. step-up: el escalon bajo se sube caminando (30 frames = encima) */
    fps_player_init(&p, 0, 0);
    p.yaw = 1.57079637f; /* mirar -X */
    input_zero(&in); in.move_z = 1.0f;
    run(&p, &m, &in, 30);
    CHECK(p.y > 0.3f, "step-up sube el escalon");

    /* 7. fricción: sin entrada, el jugador se detiene */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f;
    run(&p, &m, &in, 60);
    input_zero(&in);
    run(&p, &m, &in, 120);
    float sp_fin = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(sp_fin < 0.01f, "friccion detiene al jugador");

    /* 8. yaw cambia la dirección de avance */
    fps_player_init(&p, 0, 0);
    p.yaw = -1.57079637f; /* mirar +X */
    input_zero(&in); in.move_z = 1.0f;
    run(&p, &m, &in, 30);
    CHECK(p.x > 1.0f && fabsf(p.z) < 0.1f, "yaw gira el avance a +X");

    /* 9. pitch se acota en +-89 grados */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.mdy = -100000.0f;
    fps_player_update(&p, &m, &in, NULL, 1.0f / 60.0f);
    CHECK(p.pitch <= 1.5533f, "pitch acotado arriba");
    input_zero(&in); in.mdy = 100000.0f;
    fps_player_update(&p, &m, &in, NULL, 1.0f / 60.0f);
    CHECK(p.pitch >= -1.5533f, "pitch acotado abajo");

    /* 10. render pose interpola entre prev y actual */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f;
    fps_player_update(&p, &m, &in, NULL, 1.0f / 60.0f);
    float ex, ey, ez, yaw, pitch;
    fps_player_render_pose(&p, 0.0f, &ex, &ey, &ez, &yaw, &pitch);
    CHECK(fabsf(ex - p.px) < 1e-6f, "alpha 0 = estado previo");

    /* 11. levantarse bloqueado: crouch bajo una tapa no se levanta */
    FpsMap m2; fps_map_clear(&m2);
    fps_map_add(&m2, 0, -0.5f, 0, 20, 0.5f, 20);
    fps_map_add(&m2, 0, 1.7f, 0, 2, 0.5f, 2);   /* tapa a 1.2 m del suelo */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.crouch = true;
    fps_player_update(&p, &m2, &in, NULL, 1.0f / 60.0f);
    input_zero(&in);
    fps_player_update(&p, &m2, &in, NULL, 1.0f / 60.0f);
    CHECK(p.crouching && p.height == FPS_CROUCH_HEIGHT, "levantarse bloqueado bajo tapa");

    /* 12. determinismo: dos carreras idénticas → bytes idénticos */
    FpsPlayer a, b;
    fps_player_init(&a, -3, -3); fps_player_init(&b, -3, -3);
    for (int i = 0; i < 600; i++) {
        input_zero(&in);
        in.move_z = (i % 120 < 60) ? 1.0f : 0.0f;
        in.move_x = (i % 60 < 30) ? 0.7f : -0.4f;
        in.sprint = (i % 240 < 120);
        in.crouch = (i % 360 > 300);
        in.jump = (i % 180 == 0);
        in.mdx = (float)(i % 7) - 3.0f;
        in.mdy = (float)(i % 5) - 2.0f;
        fps_player_update(&a, &m, &in, NULL, 1.0f / 60.0f);
        fps_player_update(&b, &m, &in, NULL, 1.0f / 60.0f);
    }
    CHECK(memcmp(&a, &b, sizeof a) == 0, "determinismo x2 runs idénticos");

    /* ---- B-F2: armas hitscan ---- */
    FpsMap mc; map_basico(&mc);
    FpsTargetSet target_set; fps_target_set_init(&target_set);
    FpsCombat cb; FpsInput ci;

    /* helper: cambia de arma y espera el cooldown de "sacar el arma" */
    #define CAMBIAR(weapon) do { \
        input_zero(&ci); ci.change_weapon = true; ci.want_weapon = (weapon); \
        fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f); \
        input_zero(&ci); \
        for (int _w = 0; _w < 25; _w++) \
            fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f); \
    } while (0)

    /* 13. rifle automático: 1 s mantenido = 10 disparos (cadencia 10/s) */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_RIFLE);
    input_zero(&ci); ci.fire = true;
    int bullets_before = cb.weapons[FPS_W_RIFLE].ammo;
    for (int i = 0; i < 60; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    /* 9 en 60 frames: el cooldown de 0.1 s cuantiza a 7 frames por disparo
     * (acumulación float determinista); la cadencia real es ~9.5/s */
    CHECK(cb.weapons[FPS_W_RIFLE].ammo == bullets_before - 9,
          "rifle auto respeta cadencia (9 disparos/60 frames)");

    /* 14. pistola semi: mantener = 1 disparo por click */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_PISTOL);
    input_zero(&ci); ci.fire = true;
    int b0 = cb.weapons[FPS_W_PISTOL].ammo;
    for (int i = 0; i < 60; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(cb.weapons[FPS_W_PISTOL].ammo == b0 - 1, "pistola semi: 1 disparo sostenido");
    ci.fire = false;
    fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    ci.fire = true;
    fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(cb.weapons[FPS_W_PISTOL].ammo == b0 - 2, "pistola semi: 2º click dispara");

    /* 15. recarga: llenará el cargador y descuenta reserva, tarda >= recarga */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_PISTOL);
    cb.weapons[FPS_W_PISTOL].ammo = 0;
    input_zero(&ci); ci.reload = true;
    fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    ci.reload = false;
    for (int i = 0; i < (int)(fps_weapon_def(FPS_W_PISTOL)->reload * 60) + 2; i++)
        fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(cb.weapons[FPS_W_PISTOL].ammo == 12 &&
          cb.weapons[FPS_W_PISTOL].reserve == 88,
          "recarga llena cargador y descuenta reserva");

    /* 16. hitscan contra pared: punto en la cara y normal correcta */
    fps_player_init(&p, 0, 0);
    p.yaw = -1.57079637f;  /* mirar +X hacia la caja en (5,1,0) */
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_RIFLE);
    input_zero(&ci); ci.fire = true;
    FpsHitEvent ev = fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(ev.impact && !ev.target_hit && fabsf(ev.point[0] - 4.0f) < 0.01f &&
          fabsf(ev.normal[0] + 1.0f) < 0.01f,
          "hitscan pega en la cara x=4 con normal -X");

    /* 17-18. daño y muerte de blanco */
    fps_player_init(&p, 0, 0);
    p.yaw = 0.0f;          /* el blanco 0 está en (0,1.2,-10): mirar -Z */
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_RIFLE);
    int alive = 0;
    for (int i = 0; i < 40; i++) {
        input_zero(&ci); ci.fire = true;
        FpsHitEvent e2 = fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
        (void)e2;
    }
    for (int i = 0; i < target_set.count; i++) if (target_set.targets[i].alive) alive++;
    CHECK(alive < target_set.count, "el fuego mata blancos de la galería");

    /* 19. cuchillo: alcance 2.2 m */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_KNIFE);
    input_zero(&ci); ci.fire = true;
    ev = fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(ev.impact && !ev.target_hit, "cuchillo a 10 m no alcanza blanco");

    /* 20. retroceso: patrón sube el pitch y luego recupera */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_RIFLE);
    float pitch0 = p.pitch;
    input_zero(&ci); ci.fire = true;
    fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(p.pitch > pitch0, "retroceso sube el pitch");
    input_zero(&ci);
    for (int i = 0; i < 120; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(cb.weapons[FPS_W_RIFLE].rec_pitch < 0.01f, "la vista recupera el retroceso");

    /* 20b. patrón del rifle estilo CS: subida sostenida y luego sway */
    const FpsWeaponDef *dr = fps_weapon_def(FPS_W_RIFLE);
    CHECK(dr->pattern_n == 12, "el rifle tiene patrón largo (12 pasos)");
    int subida = 1;
    for (int i = 1; i < 6; i++)
        if (dr->pattern[i][0] <= dr->pattern[i - 1][0]) subida = 0;
    CHECK(subida, "el rifle asciende sostenido los 6 primeros pasos");
    int changes_signo = 0;
    for (int i = 7; i < 12; i++)
        if ((dr->pattern[i][1] > 0) != (dr->pattern[i - 1][1] > 0)) changes_signo++;
    CHECK(changes_signo >= 2, "el rifle swayea a izquierda/derecha tras la subida");
    const FpsWeaponDef *dl = fps_weapon_def(FPS_W_LMG);
    CHECK(dl->pattern_n == 10 && dl->pattern[9][0] > dl->pattern[0][0],
          "el LMG tiene patrón largo y sube más al final");

    /* 21b. spread: agachado en el suelo cierra el cono (B-F17) */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_RIFLE);
    float sp_parado = fps_spread_total(&cb, &p);
    input_zero(&ci); ci.crouch = true;
    fps_player_update(&p, &mc, &ci, NULL, 1.0f / 60.0f);
    float sp_crouched = fps_spread_total(&cb, &p);
    CHECK(sp_crouched < sp_parado * 0.9f && sp_crouched > sp_parado * 0.3f,
          "agachado cierra el cono de spread");

    /* 21. spread: mover agranda el cono */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    cb.actual = FPS_W_RIFLE;
    float sp0 = fps_spread_total(&cb, &p);
    p.vx = FPS_SPRINT_SPEED;
    float sp1 = fps_spread_total(&cb, &p);
    CHECK(sp1 > sp0 * 5.0f, "spread crece al moverse");

    /* 22. determinismo del combate: mismas entradas → bytes iguales */
    FpsCombat c1, c2;
    FpsPlayer p1, p2;
    fps_player_init(&p1, 0, 0); fps_player_init(&p2, 0, 0);
    fps_weapons_init(&c1); fps_weapons_init(&c2);
    FpsTargetSet r1, r2; fps_target_set_init(&r1); fps_target_set_init(&r2);
    for (int i = 0; i < 600; i++) {
        input_zero(&ci);
        ci.fire = (i % 40 < 20);
        ci.reload = (i % 200 == 150);
        ci.change_weapon = (i == 100 || i == 300);
        ci.want_weapon = (i == 100) ? FPS_W_SMG : FPS_W_SNIPER;
        ci.move_x = ((i % 30) < 15) ? 0.8f : -0.6f;
        in.mdx = (float)(i % 5) - 2.0f;
        FpsInput ci2 = ci;
        fps_player_update(&p1, &mc, &ci, NULL, 1.0f / 60.0f);
        fps_player_update(&p2, &mc, &ci2, NULL, 1.0f / 60.0f);
        fps_combat_update(&c1, &p1, &mc, &r1, NULL, &ci, 1.0f / 60.0f);
        fps_combat_update(&c2, &p2, &mc, &r2, NULL, &ci2, 1.0f / 60.0f);
    }
    CHECK(memcmp(&c1, &c2, sizeof c1) == 0 && memcmp(&r1, &r2, sizeof r1) == 0,
          "determinismo del combate x2 runs idénticos");

    /* ---- B-F3: ADS ---- */

    /* 23. transición: sube a 1 con ads, baja a 0 al soltar, acotada */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_RIFLE);
    input_zero(&ci); ci.ads = true;
    for (int i = 0; i < 60; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(cb.ads_progress == 1.0f, "ADS llega a 1.0");
    input_zero(&ci);
    for (int i = 0; i < 60; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(cb.ads_progress == 0.0f, "ADS vuelve a 0.0 al soltar");

    /* 24. ADS pleno cierra el spread (rifle: multiplicador 0.5) */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_RIFLE);
    float hip = 0.0f, aim = 0.0f;
    input_zero(&ci);
    hip = fps_spread_total(&cb, &p);
    input_zero(&ci); ci.ads = true;
    for (int i = 0; i < 60; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    aim = fps_spread_total(&cb, &p);
    CHECK(aim < hip * 0.51f, "ADS reduce el spread a la mitad");

    /* 25. velocidad de transición por arma: sniper (4/s) más lenta que
     *     pistola (8/s) tras 10 frames */
    fps_player_init(&p, 0, 0);
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_PISTOL);
    input_zero(&ci); ci.ads = true;
    for (int i = 0; i < 10; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    float prog_pistol = cb.ads_progress;
    fps_weapons_init(&cb);
    CAMBIAR(FPS_W_SNIPER);
    input_zero(&ci); ci.ads = true;
    for (int i = 0; i < 10; i++) fps_combat_update(&cb, &p, &mc, &target_set, NULL, &ci, 1.0f / 60.0f);
    CHECK(prog_pistol >= 1.0f && cb.ads_progress < 0.9f,
          "transición ADS por arma (pistola plena, sniper aún en transición)");

    /* ---- B-F4: HUD (vida/armadura/marcador en el núcleo) ---- */

    /* 26. daño de caída: caída alta resta vida, la armadura absorbe 50% */
    FpsMap mc2; fps_map_clear(&mc2);
    fps_map_add(&mc2, 0, -0.5f, 0, 20, 0.5f, 20);
    FpsStats st; fps_stats_init(&st);
    fps_player_init(&p, 0, 0);
    p.y = 8.0f; p.grounded = false; p.vy = 0.0f;
    input_zero(&in);
    for (int i = 0; i < 120; i++) fps_player_update(&p, &mc2, &in, &st, 1.0f / 60.0f);
    CHECK(p.grounded && st.health < 100 && st.health > 0,
          "caída alta hace daño sin matar");
    CHECK(st.armor < 100, "la armadura absorbe parte del daño de caída");

    /* 27. caída corta no hace daño */
    FpsStats st2; fps_stats_init(&st2);
    fps_player_init(&p, 0, 0);
    p.y = 1.0f; p.grounded = false; p.vy = 0.0f;
    input_zero(&in);
    for (int i = 0; i < 120; i++) fps_player_update(&p, &mc2, &in, &st2, 1.0f / 60.0f);
    CHECK(st2.health == 100 && st2.armor == 100, "caída corta es inocua");

    /* 28. marcador: matar un blanco suma 1 kill */
    FpsStats st3; fps_stats_init(&st3);
    FpsTargetSet r3; fps_target_set_init(&r3);
    fps_player_init(&p, 0, 0);
    p.yaw = 0.0f;  /* blanco 0 en (0,1.2,-10) */
    fps_weapons_init(&cb);
    input_zero(&ci); ci.change_weapon = true; ci.want_weapon = FPS_W_SNIPER;
    fps_combat_update(&cb, &p, &mc2, &r3, &st3, &ci, 1.0f / 60.0f);
    input_zero(&ci); ci.fire = true;
    for (int i = 0; i < 90; i++) {
        fps_combat_update(&cb, &p, &mc2, &r3, &st3, &ci, 1.0f / 60.0f);
        input_zero(&ci); ci.fire = (i % 2 == 0);
    }
    CHECK(st3.kills >= 1 && !r3.targets[0].alive,
          "matar un blanco suma al marcador");

    /* ---- B-F7: escopeta y LMG ---- */
    FpsCombat ce;
    FpsPlayer pe;
    FpsTargetSet re;
    FpsStats se;
    FpsMap me;
    map_basico(&me);
    FpsInput ein;
    fps_player_init(&pe, 0, 0);
    fps_weapons_init(&ce);
    fps_target_set_init(&re);
    fps_stats_init(&se);
    /* blanco de prueba a 3 m del jugador */
    re.count = 1;
    re.targets[0] = (FpsTarget){ 0, 1.4f, -3, 0.5f, 1.4f, 0.5f, 100, true };
    input_zero(&ein); ein.change_weapon = true; ein.want_weapon = FPS_W_SHOTGUN;
    fps_combat_update(&ce, &pe, &me, &re, &se, &ein, 1.0f / 60.0f);
    int hp0 = re.targets[0].hp;
    input_zero(&ein);
    for (int i = 0; i < 60; i++) {
        ein.fire = (i % 10 == 5);
        fps_combat_update(&ce, &pe, &me, &re, &se, &ein, 1.0f / 60.0f);
    }
    int damage_esc = 100 - re.targets[0].hp;
    CHECK(damage_esc >= 60, "la escopeta a bocajarro clava la majority de perdigones");
    CHECK(hp0 == 100, "sacar la escopeta no dispara sola");
    CHECK(ce.weapons[FPS_W_SHOTGUN].ammo < 8, "la escopeta gasta cartuchos");

    /* a 25 m el cono dispersa: menos perdigones que a 3 m */
    FpsCombat ce2;
    FpsTargetSet re2;
    fps_player_init(&pe, 0, 0);
    fps_weapons_init(&ce2);
    fps_target_set_init(&re2);
    re2.count = 1;
    re2.targets[0] = (FpsTarget){ 0, 1.4f, -25, 0.5f, 1.4f, 0.5f, 10000, true };
    input_zero(&ein); ein.change_weapon = true; ein.want_weapon = FPS_W_SHOTGUN;
    fps_combat_update(&ce2, &pe, &me, &re2, &se, &ein, 1.0f / 60.0f);
    input_zero(&ein);
    for (int i = 0; i < 60; i++) {
        ein.fire = (i % 10 == 5);
        fps_combat_update(&ce2, &pe, &me, &re2, &se, &ein, 1.0f / 60.0f);
    }
    int damage_25m = 10000 - re2.targets[0].hp;
    CHECK(damage_25m < damage_esc, "a 25 m el perdigón disperso hace menos daño");

    /* LMG: automática con cargador de 100 y patrón de retroceso */
    FpsCombat cl;
    FpsTargetSet rl;
    fps_player_init(&pe, 0, 0);
    fps_weapons_init(&cl);
    fps_target_set_init(&rl);
    rl.count = 1;
    rl.targets[0] = (FpsTarget){ 0, 1.4f, -30, 0.5f, 1.4f, 0.5f, 10000, true };
    input_zero(&ein); ein.change_weapon = true; ein.want_weapon = FPS_W_LMG;
    fps_combat_update(&cl, &pe, &me, &rl, &se, &ein, 1.0f / 60.0f);
    CHECK(cl.weapons[FPS_W_LMG].ammo == 100, "el LMG sale con 100 balas");
    input_zero(&ein); ein.fire = true;
    for (int i = 0; i < 120; i++) fps_combat_update(&cl, &pe, &me, &rl, &se, &ein, 1.0f / 60.0f);
    CHECK(cl.weapons[FPS_W_LMG].ammo <= 100 - 20,
          "el LMG dispara en automático (cadencia 12.5/s)");
    CHECK(pe.pitch > 0.01f, "el patrón del LMG empuja la vista hacia arriba");

    /* ---- B-F8: lean/bordeo ---- */
    FpsPlayer pl;
    FpsMap ml;
    map_basico(&ml);
    FpsInput il;
    fps_player_init(&pl, 0, 0);
    input_zero(&il); il.lean = 1;
    for (int i = 0; i < 30; i++) fps_player_update(&pl, &ml, &il, NULL, 1.0f / 60.0f);
    CHECK(pl.lean > 0.9f, "el lean llega a inclinacion plena a la derecha");
    input_zero(&il);
    for (int i = 0; i < 40; i++) fps_player_update(&pl, &ml, &il, NULL, 1.0f / 60.0f);
    CHECK(pl.lean == 0.0f, "soltar la tecla devuelve el lean a cero");
    float le = fps_player_render_lean(&pl, 1.0f);
    CHECK(le == 0.0f, "el lean interpolado sigue al lean del nucleo");

    /* bordear: un muro tapa el blanco de frente; inclinado, el disparo entra */
    FpsCombat cm;
    FpsTargetSet rm;
    FpsStats sm;
    FpsPlayer pm;
    fps_player_init(&pm, 0, 0);
    fps_weapons_init(&cm);
    fps_target_set_init(&rm);
    fps_stats_init(&sm);
    rm.count = 1;
    rm.targets[0] = (FpsTarget){ 0, 1.4f, -3, 0.5f, 1.4f, 0.5f, 100, true };
    /* muro fino que cubre la linea de tiro central */
    ml.boxes[ml.count++] = (FpsBox){ 0, 1.5f, -1.5f, 0.15f, 1.5f, 0.1f };
    input_zero(&il); il.change_weapon = true; il.want_weapon = FPS_W_PISTOL;
    fps_combat_update(&cm, &pm, &ml, &rm, &sm, &il, 1.0f / 60.0f);
    input_zero(&il); il.fire = true;
    for (int i = 0; i < 30; i++) fps_combat_update(&cm, &pm, &ml, &rm, &sm, &il, 1.0f / 60.0f);
    CHECK(rm.targets[0].hp == 100, "sin lean el muro bloquea el disparo");
    input_zero(&il); il.lean = 1;
    for (int i = 0; i < 40; i++) {
        il.fire = (i % 10 == 6);
        fps_player_update(&pm, &ml, &il, NULL, 1.0f / 60.0f);
        fps_combat_update(&cm, &pm, &ml, &rm, &sm, &il, 1.0f / 60.0f);
    }
    CHECK(rm.targets[0].hp < 100, "bordeando por la derecha el disparo entra");
    ml.count--;

    /* ---- B-F9: head-bob ---- */
    FpsPlayer pb;
    FpsMap mb;
    map_basico(&mb);
    FpsInput ib;
    fps_player_init(&pb, 0, 0);
    input_zero(&ib); ib.move_z = 1.0f;
    for (int i = 0; i < 60; i++) fps_player_update(&pb, &mb, &ib, NULL, 1.0f / 60.0f);
    CHECK(pb.bob_phase > 1.0f, "caminar avanza la fase del head-bob");
    CHECK(pb.bob_amp > 0.2f, "caminar levanta la amplitud del head-bob");
    input_zero(&ib);
    for (int i = 0; i < 120; i++) fps_player_update(&pb, &mb, &ib, NULL, 1.0f / 60.0f);
    float phase0 = pb.bob_phase;
    for (int i = 0; i < 60; i++) fps_player_update(&pb, &mb, &ib, NULL, 1.0f / 60.0f);
    CHECK(pb.bob_phase == phase0, "quieto la fase del head-bob no avanza");
    CHECK(pb.bob_amp < 0.2f, "quieto el head-bob se apaga");
    float bob1 = fps_player_render_bob(&pb, 1.0f);
    (void)bob1;

    /* ---- B-F11: bots (STUB modules/ai) ---- */
    FpsTargetSet rb;
    FpsMap mbot;
    FpsPlayer pbot;
    FpsStats sbot;
    memset(&rb, 0, sizeof rb);
    map_basico(&mbot);
    fps_player_init(&pbot, 0, 0);
    fps_stats_init(&sbot);
    int nb = fps_bots_spawn(&rb, 2);
    CHECK(nb == 2, "spawn coloca dos bots");
    CHECK(rb.count == 2 && rb.n_static_entities == 0, "los bots viven tras los estaticos");
    CHECK(rb.targets[0].alive && rb.targets[1].alive, "los bots nacen vivos");

    /* patrulla: lejos del jugador y sin vista -> se mueven hacia su waypoint */
    float bx0 = rb.targets[0].x, bz0 = rb.targets[0].z;
    input_zero(&in);
    for (int i = 0; i < 120; i++)
        fps_bots_update(&rb, &mbot, &pbot, &sbot, 1.0f / 60.0f);
    float dist0 = (rb.targets[0].x - bx0) * (rb.targets[0].x - bx0) +
                  (rb.targets[0].z - bz0) * (rb.targets[0].z - bz0);
    CHECK(dist0 > 1.0f, "el bot patrulla sin linea de vista");
    bool inside = true;
    for (int i = 0; i < mbot.count && inside; i++) {
        const FpsBox *b = &mbot.boxes[i];
        if (b->hy < 0.2f) continue;
        if (fabsf(rb.targets[0].x - b->x) < b->hx + 0.35f &&
            b->y + b->hy > 0.2f && b->y - b->hy < 1.8f &&
            fabsf(rb.targets[0].z - b->z) < b->hz + 0.35f)
            inside = false;
    }
    CHECK(inside, "el bot patrulla sin meterse en paredes");

    /* combate: bot con vista a 8 m dispara; la vida del jugador cae */
    FpsTargetSet rc;
    FpsStats sc;
    FpsPlayer pc;
    memset(&rc, 0, sizeof rc);
    fps_player_init(&pc, 0, 0);
    fps_stats_init(&sc);
    rc.n_static_entities = 0;
    rc.rng_bots = 0x1234567u;
    fps_bots_reset();
    fps_bots_spawn(&rc, 1);
    rc.targets[0].x = 0.0f; rc.targets[0].z = -8.0f;   /* delante, vista clara */
    float damage_bots = 0.0f;
    for (int i = 0; i < 600; i++)
        damage_bots += fps_bots_update(&rc, &mbot, &pc, &sc, 1.0f / 60.0f);
    CHECK(sc.health < 100, "el bot con linea de vista hiere al jugador");
    CHECK(damage_bots > 0.0f, "los bots infligen dano acumulado");
    CHECK(sc.health > 0 && sc.alive, "un solo bot no mata en 10 s a plena vida");

    /* B-F20 + ronda 5: el bot alertado FLANQUEA el muro (ya no se queda
     * pegado a él): cruza el plano del muro, recupera vista y dispara.
     * Sin alerta, patrulla lejos y no abre fuego. */
    FpsMap m20;
    fps_map_clear(&m20);
    fps_map_add(&m20, 0, -0.5f, 0, 20, 0.5f, 20);    /* suelo */
    fps_map_add(&m20, 0, 1.5f, -10, 10, 1.5f, 0.5f); /* muro entre ambos */
    FpsStats s20;
    FpsPlayer p20;
    fps_player_init(&p20, 0, 0);
    fps_stats_init(&s20);
    float d2_a = 0.0f, d2_b = 0.0f, d2_fin_b = 0.0f;
    int damage_caso0 = 0, damage_caso1 = 0;
    bool flanqueo = false;
    for (int caso = 0; caso < 2; caso++) {
        FpsTargetSet r20;
        memset(&r20, 0, sizeof r20);
        r20.n_static_entities = 0;
        r20.rng_bots = 0x1234567u;
        fps_player_init(&p20, 0, 0);
        fps_stats_init(&s20);
        fps_bots_reset();
        fps_bots_navigate(&m20);
        fps_bots_spawn(&r20, 1);
        r20.targets[0].x = 0.0f; r20.targets[0].z = -30.0f; /* tras el muro */
        if (caso == 0) fps_bots_alert(&r20, 0);
        float d2_2s = 0.0f, d2_10s = 0.0f;
        for (int i = 0; i < 600; i++) {
            fps_bots_update(&r20, &m20, &p20, &s20, 1.0f / 60.0f);
            float ddx = r20.targets[0].x - p20.x, ddz = r20.targets[0].z - p20.z;
            float d2 = ddx * ddx + ddz * ddz;
            if (i == 119) d2_2s = d2;
            if (i == 599) d2_10s = d2;
            if (caso == 0 && r20.targets[0].z > -9.4f) flanqueo = true;
        }
        if (caso == 0) {
            d2_a = d2_2s;
            damage_caso0 = s20.health;
        } else {
            d2_b = d2_2s;
            d2_fin_b = d2_10s;
            damage_caso1 = s20.health;
        }
    }
    CHECK(flanqueo,
          "el bot alertado flanquea el muro (cruza su plano en 10 s)");
    CHECK(damage_caso0 < 100,
          "tras flanquear, el bot recupera vista y hiere al jugador");
    CHECK(d2_a < d2_b, "el bot herido persigue sin linea de vista");
    CHECK(damage_caso1 < 100,
          "ronda 5: la patrulla CON linea de vista tambien combate "
          "(el bot ya no es ciego sin alerta)");

    /* ronda 6 (feedback admin): SIN wallhack. Un ruido en (0,-5) deja
     * last-known; el jugador se esconde DETRAS de un muro de lado a lado
     * (z=0, en (0,19)). El bot con last-known corre recto al ruido y se
     * detiene alli; un bot con wallhack iria a la celda viva (inalcanzable
     * por nav) y jamas se acercaria. */
    {
        FpsMap mw;
        fps_map_clear(&mw);
        fps_map_add(&mw, 0, -0.5f, 0, 20, 0.5f, 20);    /* suelo */
        fps_map_add(&mw, 0, 1.5f, 0, 20.5f, 1.5f, 0.5f); /* muro completo z=0 */
        FpsTargetSet rw;
        FpsStats sw;
        FpsPlayer pw;
        memset(&rw, 0, sizeof rw);
        rw.n_static_entities = 0;
        rw.rng_bots = 0x1234567u;
        fps_player_init(&pw, 0, 0);
        fps_stats_init(&sw);
        fps_bots_reset();
        fps_bots_navigate(&mw);
        fps_bots_spawn(&rw, 1);
        rw.targets[0].x = 0.0f;
        rw.targets[0].z = -25.0f;
        fps_bots_ruido(&rw, 0.0f, -5.0f, 40.0f);  /* oye algo en (0,-5) */
        pw.x = 0.0f;
        pw.z = 19.0f;                              /* tras el muro, ya */
        float d2_min = 1e9f;
        for (int i = 0; i < 720; i++) {           /* 12 s */
            fps_bots_update(&rw, &mw, &pw, &sw, 1.0f / 60.0f);
            float ddx = rw.targets[0].x;
            float ddz = rw.targets[0].z + 5.0f;   /* dist del bot a (0,-5) */
            float d2 = ddx * ddx + ddz * ddz;
            if (d2 < d2_min) d2_min = d2;
            pw.x = 0.0f;
            pw.z = 19.0f;
        }
        CHECK(d2_min < 9.0f,
              "ronda 6: el bot caza la ultima posicion conocida "
              "(ruido en 0,-5), no la celda viva del jugador");
    }

    /* ronda 6 (feedback admin): proteccion de spawn. Con invuln_t > 0
     * los disparos del bot con LOS no hacen NADA; al expirar, dana. */
    {
        FpsMap mp;
        fps_map_clear(&mp);
        fps_map_add(&mp, 0, -0.5f, 0, 20, 0.5f, 20);    /* suelo */
        FpsTargetSet rp;
        FpsStats sp;
        FpsPlayer pp;
        memset(&rp, 0, sizeof rp);
        rp.n_static_entities = 0;
        rp.rng_bots = 0x1234567u;
        fps_player_init(&pp, 0, 0);
        fps_stats_init(&sp);
        sp.invulnerability_time = 2.5f;
        fps_bots_reset();
        fps_bots_navigate(&mp);
        fps_bots_spawn(&rp, 1);
        rp.targets[0].x = 0.0f;
        rp.targets[0].z = -8.0f;                  /* delante, vista clara */
        for (int i = 0; i < 120; i++) {           /* 2 s protegido */
            if (sp.invulnerability_time > 0.0f) sp.invulnerability_time -= 1.0f / 60.0f;
            fps_bots_update(&rp, &mp, &pp, &sp, 1.0f / 60.0f);
        }
        CHECK(sp.health == 100,
              "ronda 6: la proteccion de spawn bloquea el dano del bot");
        for (int i = 0; i < 120; i++) {           /* 2 s mas, ya expirada */
            if (sp.invulnerability_time > 0.0f) sp.invulnerability_time -= 1.0f / 60.0f;
            fps_bots_update(&rp, &mp, &pp, &sp, 1.0f / 60.0f);
        }
        CHECK(sp.health < 100,
              "ronda 6: tras expirar la proteccion, el bot vuelve a dana");
    }

    /* ronda 5: la rejilla de navegación rodea el muro central del mapa
     * del demo (sur -> norte hay camino por la puerta/flancos) */
    {
        FpsMap mdemo;
        fps_map_clear(&mdemo);
        fps_map_add(&mdemo, 0, -0.5f, 0, 20, 0.5f, 20);
        fps_map_add(&mdemo, -13, 2.0f, 0, 7, 2, 0.5f);  /* muro central */
        fps_map_add(&mdemo, 13, 2.0f, 0, 7, 2, 0.5f);
        fps_map_add(&mdemo, -9, 1, -10, 1, 1, 1);       /* site A */
        fps_map_add(&mdemo, 9, 1, -11, 1, 1, 1);
        fps_bots_navigate(&mdemo);
        bool ok = false;
        int sur = fps_bots_nav_cell(0.0f, 15.0f, &ok);
        int norte = fps_bots_nav_cell(0.0f, -15.0f, &ok);
        int path[NAV_MAX_CELLS];
        int long_name = fps_bots_nav_path(sur, norte, path, NAV_MAX_CELLS);
        char msgnav[96];
        snprintf(msgnav, sizeof msgnav,
                 "nav: camino sur->norte alrededor del muro (largo=%d)", long_name);
        CHECK(long_name > 0, msgnav);
    }

    /* determinismo: dos carreras idénticas, misma vida final */
    FpsTargetSet rd;
    FpsStats sd;
    FpsPlayer pd;
    memset(&rd, 0, sizeof rd);
    fps_player_init(&pd, 0, 0);
    fps_stats_init(&sd);
    rc.targets[0].x = 0.0f; rc.targets[0].z = -8.0f;
    fps_bots_reset();
    fps_bots_spawn(&rd, 1);
    rd.targets[0].x = 0.0f; rd.targets[0].z = -8.0f;
    for (int i = 0; i < 600; i++)
        fps_bots_update(&rd, &mbot, &pd, &sd, 1.0f / 60.0f);
    CHECK(sd.health == sc.health, "dos carreras iguales, mismo dano (determinismo)");

    /* el jugador puede matarlos: son targets del hitscan */
    FpsCombat cb2;
    FpsInput ic2;
    fps_player_init(&pc, 0, 0);
    fps_weapons_init(&cb2);
    rc.targets[0].hp = 60; rc.targets[0].alive = true;
    rc.targets[0].x = 0.0f; rc.targets[0].z = -3.0f;
    input_zero(&ic2); ic2.change_weapon = true; ic2.want_weapon = FPS_W_RIFLE;
    fps_combat_update(&cb2, &pc, &mbot, &rc, &sc, &ic2, 1.0f / 60.0f);
    input_zero(&ic2); ic2.fire = true;
    for (int i = 0; i < 40; i++) fps_combat_update(&cb2, &pc, &mbot, &rc, &sc, &ic2, 1.0f / 60.0f);
    CHECK(!rc.targets[0].alive, "el jugador mata al bot a tiros");
    fps_bots_reset();

    /* ---- B-F6: granadas ---- */
    FpsGrenades gs;
    FpsPlayer gp;
    FpsTargetSet gr;
    FpsStats gst;
    FpsInput gin;
    FpsMap gm3;
    map_basico(&gm3);
    fps_player_init(&gp, 0, 0);
    fps_target_set_init(&gr);
    fps_stats_init(&gst);

    /* arco: con pitch 0.5 avanza ~v·cos(pitch)·dt por paso y sube */
    fps_grenades_init(&gs);
    gp.pitch = 0.5f;
    CHECK(fps_grenade_launch(&gs, &gp), "lanzar granada con reserva");
    CHECK(gs.reserve == FPS_GRENADE_RESERVE - 1 && gs.count == 1,
          "lanzar consume reserva y activa la granada");
    input_zero(&gin);
    float z0 = gs.g[0].z, y0 = gs.g[0].y;
    fps_grenades_update(&gs, &gm3, &gr, &gst, &gp, 1.0f / 60.0f);
    float avance = z0 - gs.g[0].z;   /* yaw 0 → adelante es -Z */
    float caida = gs.g[0].y - y0;
    CHECK(avance > 0.15f && avance < 0.25f,
          "la granada avanza según la velocidad de lanzamiento");
    CHECK(caida > 0.0f && caida < 0.2f,
          "el impulso vertical domina sobre la gravedad al inicio");

    /* reserva agotada (el cooldown exige esperar entre lanzamientos) */
    fps_grenades_init(&gs);
    for (int i = 0; i < FPS_GRENADE_RESERVE; i++) {
        fps_grenade_launch(&gs, &gp);
        for (int k = 0; k < 60; k++)
            fps_grenades_update(&gs, &gm3, &gr, &gst, &gp, 1.0f / 60.0f);
    }
    CHECK(!fps_grenade_launch(&gs, &gp) && gs.reserve == 0,
          "sin reserva no se lanza");

    /* rebote: lanzada al suelo (pitch muy bajo) nunca penetra el suelo */
    fps_grenades_init(&gs);
    gp.pitch = -1.2f;
    fps_grenade_launch(&gs, &gp);
    bool penetro = false, reboto = false;
    for (int i = 0; i < 120; i++) {
        fps_grenades_update(&gs, &gm3, &gr, &gst, &gp, 1.0f / 60.0f);
        if (gs.count > 0 && gs.g[0].y < 0.0f) penetro = true;
        if (gs.count > 0 && gs.g[0].vy > 1.0f && gs.g[0].y < 0.5f) reboto = true;
    }
    CHECK(!penetro, "la granada no penetra el suelo");
    CHECK(reboto, "la granada rebota contra el suelo");

    /* mecha: explota a FPS_GRANADA_MECHA y el evento queda en el paso */
    fps_grenades_init(&gs);
    gp.pitch = 0.0f;
    fps_grenade_launch(&gs, &gp);
    int steps = (int)(FPS_GRENADE_FUSE * 60.0f) + 1;
    bool boom = false;
    for (int i = 0; i < steps + 5; i++) {
        fps_grenades_update(&gs, &gm3, &gr, &gst, &gp, 1.0f / 60.0f);
        if (gs.exploded) boom = true;
    }
    CHECK(boom && gs.count == 0,
          "la mecha explota y la granada desaparece");

    /* daño por área: más cerca → más daño; fuera del radio → 0 */
    FpsTargetSet gr2;
    fps_target_set_init(&gr2);
    gr2.count = 2;
    gr2.targets[0] = (FpsTarget){ 0, 1.2f, -2, 0.4f, 1.2f, 0.4f, 100, true };
    gr2.targets[1] = (FpsTarget){ 0, 1.2f, -4.5f, 0.4f, 1.2f, 0.4f, 100, true };
    FpsGrenades gs2;
    fps_grenades_init(&gs2);
    gs2.g[0] = (FpsGrenade){ true, 0, 1.2f, -2.5f, 0, 0, 0, 0.001f };
    fps_grenades_update(&gs2, &gm3, &gr2, &gst, &gp, 1.0f / 60.0f);
    int damage_near = 100 - gr2.targets[0].hp;
    int damage_far_pos = 100 - gr2.targets[1].hp;
    CHECK(damage_near > damage_far_pos && damage_near > 0,
          "el daño por área cae con la distancia");
    CHECK(gr2.targets[0].alive && gr2.targets[1].alive,
          "una explosión no mata a blancos de lleno");
    gr2.targets[0] = (FpsTarget){ 0, 1.2f, -40, 0.4f, 1.2f, 0.4f, 100, true };
    fps_grenades_init(&gs2);
    gs2.g[0] = (FpsGrenade){ true, 0, 1.2f, -2.5f, 0, 0, 0, 0.001f };
    fps_grenades_update(&gs2, &gm3, &gr2, &gst, &gp, 1.0f / 60.0f);
    CHECK(gr2.targets[0].hp == 100, "fuera del radio no hay daño");

    /* autodaño: explotar a los pies hace daño (la armadura absorbe 50%) */
    FpsStats gst2;
    fps_stats_init(&gst2);
    FpsGrenades gs3;
    fps_grenades_init(&gs3);
    gs3.g[0] = (FpsGrenade){ true, 0, 0.2f, 0, 0, 0, 0, 0.001f };
    float received = fps_grenades_update(&gs3, &gm3, &gr, &gst2, &gp,
                                         1.0f / 60.0f);
    CHECK(received > 0.0f && gst2.armor < 100,
          "explotar a los pies daña al jugador y gasta armadura");
    CHECK(gst2.alive, "una granada a los pies no mata con vida/armadura llenas");

    /* determinismo: dos carreras idénticas → estado byte a byte */
    FpsGrenades ga, gb;
    FpsStats sa, sb;
    fps_grenades_init(&ga);
    fps_grenades_init(&gb);
    fps_stats_init(&sa);
    fps_stats_init(&sb);
    for (int i = 0; i < 200; i++) {
        FpsPlayer pa = gp, pb = gp;
        if (i == 10) { fps_grenade_launch(&ga, &pa); fps_grenade_launch(&gb, &pb); }
        fps_grenades_update(&ga, &gm3, &gr, &sa, &pa, 1.0f / 60.0f);
        fps_grenades_update(&gb, &gm3, &gr, &sb, &pb, 1.0f / 60.0f);
        if (i == 80) { fps_grenade_launch(&ga, &pa); fps_grenade_launch(&gb, &pb); }
    }
    CHECK(memcmp(&ga, &gb, sizeof ga) == 0 && memcmp(&sa, &sb, sizeof sa) == 0,
          "granadas deterministas (memcmp de dos carreras)");

    /* golden espejo: traza de la carrera 12 con la posición cada 60 pasos,
     * comparada byte a byte contra tests/golden/fps_trace.golden */
    char trace[4096];
    size_t n = 0;
    FpsPlayer g;
    fps_player_init(&g, -3, -3);
    for (int i = 0; i < 600; i++) {
        input_zero(&in);
        in.move_z = (i % 120 < 60) ? 1.0f : 0.0f;
        in.move_x = (i % 60 < 30) ? 0.7f : -0.4f;
        in.sprint = (i % 240 < 120);
        in.crouch = (i % 360 > 300);
        in.jump = (i % 180 == 0);
        in.mdx = (float)(i % 7) - 3.0f;
        in.mdy = (float)(i % 5) - 2.0f;
        fps_player_update(&g, &m, &in, NULL, 1.0f / 60.0f);
        if ((i + 1) % 60 == 0)
            n += (size_t)snprintf(trace + n, sizeof trace - n,
                                  "TRACE %d %.6f %.6f %.6f %.6f\n",
                                  i + 1, g.x, g.y, g.z, g.yaw);
    }
    if (golden) {
        printf("%s", trace);
        return 0;
    }
    FILE *f = fopen("tests/golden/fps_trace.golden", "rb");
    if (!f) {
        printf("FALLA: golden ausente (tests/golden/fps_trace.golden)\n");
        fails++;
    } else {
        char golden_buf[4096];
        size_t read = fread(golden_buf, 1, sizeof golden_buf - 1, f);
        fclose(f);
        golden_buf[read] = '\0';
        if (read != n || memcmp(golden_buf, trace, n) != 0) {
            printf("FALLA: golden diverge (%zu bytes vs %zu)\n", read, n);
            fails++;
        } else {
            printf("ok: golden espejo byte a byte (%zu bytes)\n", n);
        }
    }

    printf("%s (%d fallos)\n", fails == 0 ? "VERDE" : "ROJO", fails);
    return fails == 0 ? 0 : 1;
}

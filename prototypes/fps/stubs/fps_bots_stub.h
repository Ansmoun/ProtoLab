/* fps_bots_stub.h — STUB: espera integración de modules/ai (steering 3D FPS)
 *
 * Pedido de capacidad enviado por el buzón al COORD (B-F11, 2026-12-16):
 * bot mínimo determinista de FPS (patrulla + persecución + disparo) mientras
 * modules/ai —hoy steering en plano 2D— gana percepción 3D y combate.
 * Stub ≠ solución: se sustituye cuando la integración aterrice.
 */
#ifndef FPS_BOTS_STUB_H
#define FPS_BOTS_STUB_H

#include "../src/fps_core.h"

#define FPS_MAX_BOTS 4

/* añade n bots vivos al rango (targets[n_estaticos..count)) y devuelve el
 * total de bots activos */
int fps_bots_spawn(FpsTargetSet *r, int n);
/* ronda 6 (feedback admin): n bots en las esquinas MAS LEJANAS a (px,pz),
 * con cooldown de primer disparo largo. Devuelve el total de bots */
int fps_bots_spawn_in(FpsTargetSet *r, int n, float px, float pz);

/* un paso fijo: percepción (línea de vista), patrulla/persecución con
 * colisión eje por eje, y disparo hitscan con jitter determinista.
 * Devuelve el daño infligido al jugador ESTE paso (0.0 si no hubo). */
float fps_bots_update(FpsTargetSet *r, const FpsMap *map, const FpsPlayer *p,
                      FpsStats *st, float dt);

/* nº de bots activos y reset del contador (para recargas de mapa) */
/* B-F20: el bot herido persigue al jugador sin linea de vista durante 5 s */
void fps_bots_alert(const FpsTargetSet *r, int target_id);

/* B-F26: true si el target id (bot) esta alertado (persigue al jugador) */
bool fps_bots_alerted(const FpsTargetSet *r, int target_id);

/* B-F27: id del bot que disparo en el ULTIMO fps_bots_update (o -1);
 * leer lo consume (vuelve a -1) */
int fps_bots_last_shot(void);

int  fps_bots_count(void);
void fps_bots_reset(void);

/* ronda 3 (feedback admin): dificultad por ronda, oído de disparos del
 * jugador y rearme entre rondas */
void fps_bots_dificultad(float mult);
void fps_bots_ruido(const FpsTargetSet *r, float x, float z, float radius);
void fps_bots_rearm(const FpsTargetSet *r);

/* ---- ronda 5: navegación + genoma evolutivo -------------------------- */
#define NAV_MAX_CELLS 1024          /* 32x32 celdas de 1.25 m */

/* construye/actualiza la rejilla de celdas caminables del mapa (llamar
 * tras construir el mapa y ANTES de spawn); si no se llama, el primer
 * fps_bots_update la deriva solo */
void fps_bots_navigate(const FpsMap *map);

/* introspección de la rejilla (para tests y depuración): celda de una
 * posición y camino BFS entre celdas (largo 0 si no hay ruta) */
int fps_bots_nav_cell(float x, float z, bool *ok);
int fps_bots_nav_path(int desde, int hasta, int *path, int max);

/* genoma del bot (afinado por tools/evolve_bots.c, misma mecánica
 * que la antena ST5 del pong): carácter, puntería y ferocidad */
typedef struct FpsBotGen {
    float reaction;     /* s al primer avistamiento            */
    float spread;       /* jitter de puntería (m a 10 m)       */
    float fire_rate;     /* s entre ráfagas                     */
    float rafaga;       /* balas por ráfaga                    */
    float agresion;     /* 0 torpe .. 1 feroz (dist. parada)   */
    float strafe_amp;   /* amplitud del strafe en duelo        */
    float speed;    /* multiplicador de velocidad          */
} FpsBotGen;

extern const FpsBotGen FPS_BOT_GEN_BASE;   /* horneado por la evolución */
void fps_bots_genome(const FpsBotGen *g);  /* NULL vuelve a la base     */
const FpsBotGen *fps_bots_genome_ver(void);

#endif

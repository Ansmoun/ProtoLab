/* fps_bots_stub.h — STUB: espera integración de modulos/ia (steering 3D FPS)
 *
 * Pedido de capacidad enviado por el buzón al COORD (B-F11, 2026-12-16):
 * bot mínimo determinista de FPS (patrulla + persecución + disparo) mientras
 * modulos/ia —hoy steering en plano 2D— gana percepción 3D y combate.
 * Stub ≠ solución: se sustituye cuando la integración aterrice.
 */
#ifndef FPS_BOTS_STUB_H
#define FPS_BOTS_STUB_H

#include "../src/fps_core.h"

#define FPS_MAX_BOTS 4

/* añade n bots vivos al rango (targets[n_estaticos..count)) y devuelve el
 * total de bots activos */
int fps_bots_spawn(FpsRango *r, int n);

/* un paso fijo: percepción (línea de vista), patrulla/persecución con
 * colisión eje por eje, y disparo hitscan con jitter determinista.
 * Devuelve el daño infligido al jugador ESTE paso (0.0 si no hubo). */
float fps_bots_update(FpsRango *r, const FpsMap *map, const FpsPlayer *p,
                      FpsStats *st, float dt);

/* nº de bots activos y reset del contador (para recargas de mapa) */
/* B-F20: el bot herido persigue al jugador sin linea de vista durante 5 s */
void fps_bots_alerta(const FpsRango *r, int blanco_id);

/* B-F26: true si el target id (bot) esta alertado (persigue al jugador) */
bool fps_bots_alertado(const FpsRango *r, int blanco_id);

/* B-F27: id del bot que disparo en el ULTIMO fps_bots_update (o -1);
 * leer lo consume (vuelve a -1) */
int fps_bots_ultimo_disparo(void);

int  fps_bots_count(void);
void fps_bots_reset(void);

/* ronda 3 (feedback admin): dificultad por ronda, oído de disparos del
 * jugador y rearme entre rondas */
void fps_bots_dificultad(float mult);
void fps_bots_ruido(const FpsRango *r, float x, float z, float radio);
void fps_bots_rearmar(const FpsRango *r);

#endif

/* gphys — ProtoLab módulo 8: Motor de Físicas.
 *
 * C99 puro, sin raylib, sin malloc por tick, DETERMINISTA: la misma
 * secuencia de GP_Step sobre dos mundos con la misma semilla de creación
 * produce los mismos estados al float (contrato con gnet: el replay DEBE
 * reproducir la física). Coherencia manda sobre realismo.
 *
 * Uso: init / tick por frame / shutdown — como todo el ecosistema.
 *   GP_World* w = GP_WorldNew(NULL);
 *   GP_Body* suelo = GP_AddBody(w, &(GP_BodyDesc){ .type=GP_STATIC, ... });
 *   ... por frame: GP_Step(w, GetFrameTime()); luego lee los GP_Body.
 *   GP_WorldFree(w);
 */
#ifndef GPHYS_H
#define GPHYS_H

#include <stdbool.h>
#include <stdint.h>

#define GPHYS_VERSION "gphys v0.3.0"

/* ---------------- presupuestos (0 = defecto) ------------------------------ */

typedef struct GPConfig {
    uint32_t maxBodies;   /* 0 = 256 cuerpos en el mundo */
    uint32_t maxContacts; /* 0 = 512 contactos por substep */
    uint32_t iterations;  /* 0 = 8 pasadas del solver por substep */
    uint32_t maxSubsteps; /* 0 = 4 substeps por frame como máximo */
    float fixedDt;        /* 0 = 1/120 s: paso fijo del determinismo */
    float gravityY;       /* tal cual (cfg NULL = -9.8; cfg {0} = 0) */
    float cellSize;       /* 0 = 4.0 unidades: celda del broadphase grid */
} GPConfig;

/* ---------------- cuerpos --------------------------------------------------- */

typedef enum {
    GP_STATIC = 0,  /* nunca se mueve: suelo, muros, rampas */
    GP_KINEMATIC,   /* se mueve por código, masa infinita: plataformas */
    GP_DYNAMIC      /* masa propia: cae, choca, rueda */
} GPBodyType;

typedef enum { GP_SHAPE_CIRCLE = 0, GP_SHAPE_BOX } GPShapeType;

typedef struct GPBodyDesc {
    GPShapeType shape;
    GPBodyType type;
    float x, y;          /* centro */
    float vx, vy;        /* velocidad inicial */
    float hx, hy;        /* caja: semiancho/alto; círculo: hx = radio */
    float angle;         /* caja: rotación en radianes (0 = AABB tal cual).
                          * Es PROPIEDAD del cuerpo (rampas, muros, pinball),
                          * no dinámica: sin velocidad angular. Círculos la
                          * ignoran. */
    float mass;          /* 0 = masa infinita (estático/cinemático) */
    float restitution;   /* 0 = plastilina, 1 = superball */
    float friction;      /* 0 = hielo, 1 = goma */
    uint32_t layer;      /* bits propios */
    uint32_t mask;       /* bits con los que colisiona: 0 = no colisiona */
} GPBodyDesc;

typedef struct GPBody {
    uint32_t id;         /* estable mientras vive el cuerpo */
    GPShapeType shape;
    GPBodyType type;
    float x, y, vx, vy;
    float hx, hy;
    float angle;         /* rotación de la caja en radianes (0 = AABB) */
    float exW, eyW;      /* semi-extentos del AABB envolvente en mundo
                          * (derivados de hx/hy/angle en AddBody: lectura) */
    float invMass;
    float restitution, friction;
    uint32_t layer, mask;
    bool grounded;       /* tocó algo "desde abajo" este frame (utilidad) */
} GPBody;

/* ---------------- mundo ----------------------------------------------------- */

typedef struct GPWorld GPWorld;

GPWorld* GP_WorldNew(const GPConfig* cfg);
void GP_WorldFree(GPWorld* w);

GPBody* GP_AddBody(GPWorld* w, const GPBodyDesc* d); /* NULL = lleno/args mal */
void GP_RemoveBody(GPWorld* w, GPBody* b);           /* swap-remove: los ids
                                                      * de OTROS no cambian */
uint32_t GP_BodyCount(const GPWorld* w);

/* avanza el mundo frameDt segundos en pasos fijos (determinismo): acumula
 * el resto; nunca da más de maxSubsteps pasos (espiral de la muerte). */
void GP_Step(GPWorld* w, float frameDt);

/* ---------------- restricciones de distancia (cadenas, ragdoll barato) ------- */

typedef struct GPLinkDesc {
    GPBody* a;      /* extremos (ambos pueden ser estáticos: link rígido) */
    GPBody* b;
    float rest;     /* longitud de reposo; 0 = usar la distancia actual */
    float motorVel; /* motor sobre rest (unid/s): >0 alarga, <0 acorta
                     * (cabrestante), 0 = link pasivo */
    float limitMin; /* límites unilaterales de rest con motor: 0 = abierto */
    float limitMax;
} GPLinkDesc;

/* une dos cuerpos con una restricción de distancia (corrección posicional
 * ponderada por masa + proyección de velocidad, estilo Verlet/PBD de la era).
 * Devuelve NULL si args mal o sin presupuesto. */
GPBody* GP_LinkAdd(GPWorld* w, const GPLinkDesc* d); /* devuelve b por
                                                      * conveniencia; NULL = error */
uint32_t GP_LinkCount(const GPWorld* w);

/* ---------------- raycast (disparos, sensores) ------------------------------- */

typedef struct GPHit {
    uint32_t bodyId; /* 0 = nada */
    float x, y;      /* punto de impacto */
    float nx, ny;    /* normal de la superficie en el impacto */
    float dist;      /* distancia recorrida hasta el impacto */
} GPHit;

/* traza un rayo (origen + dirección normalizada por ti) hasta maxDist;
 * devuelve bodyId del PRIMER golpe o 0. */
uint32_t GP_Raycast(GPWorld* w, float ox, float oy, float dx, float dy,
                    float maxDist, GPHit* hit);

/* ---------------- consulta --------------------------------------------------- */

const GPConfig* GP_WorldCfg(const GPWorld* w);

/* contrato de determinismo: true si ambos mundos tienen los mismos cuerpos
 * (número, ids y estado completo al float). Es la prueba que el replay de
 * gnet exige: misma secuencia de GP_Step = mismo estado. */
bool GP_WorldStateEquals(const GPWorld* a, const GPWorld* b);

#endif /* GPHYS_H */

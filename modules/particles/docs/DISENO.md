# DISEÑO — particles v0.4.0 (pase F0, 2026-12-18, BRAVO)

Puerta 2 del testamento: API pública completa, datos, determinismo,
límites y presupuesto, ESCRITO ANTES DEL CÓDIGO. Base: v0.3.0
(emisores-como-dato, atractor global, 10k sin pico) que se conserva
íntegra; esta unidad ABSORBE la ficha alfa-AB (pendiente U70/U81) y
cierra el hueco "colisión con mundo" del roadmap §1.1.

## 1. API nueva (sobre la de v0.3, nada se rompe)

```c
/* ---- afectores en cadena POR EMISOR (Irrlicht addAffector, como DATO) -- */
#define RLPT_MAX_AFFECTORS 4
enum {                       /* type de RLPT_Affector */
    RLPT_AFF_NONE = 0,
    RLPT_AFF_ATTRACT,        /* acelera hacia pos; strength unid/s^2;
                                radius>0 acota con caída lineal           */
    RLPT_AFF_VORTEX,         /* tangencial alrededor del eje Z que pasa por
                                pos (giro en el plano XY: 2D y vista cenital
                                3D); strength = rad/s del giro             */
    RLPT_AFF_DRAG            /* fricción EXTRA: k *= 1/(1+strength*dt)     */
};
typedef struct {
    int   type;              /* RLPT_AFF_*; NONE = slot libre              */
    float pos[3];            /* ATTRACT/VORTEX: punto de anclaje           */
    float strength;          /* ver enum                                   */
    float radius;            /* 0 = alcance infinito (solo ATTRACT)        */
} RLPT_Affector;

int RLPT_SetAffector(int emitter, int slot, const RLPT_Affector *a);
    /* slot 0..3; a=NULL limpia el slot. 0=OK, -1 argumento inválido.     */
int RLPT_AffectorCount(int emitter);   /* -1 si el emisor no existe       */

/* ---- formas de emisión (campo nuevo en RLPT_Emitter; default 0=caja) -- */
enum { RLPT_SHAPE_BOX = 0, RLPT_SHAPE_SPHERE, RLPT_SHAPE_RING };
    /* SPHERE: superficie de radio area[0] (distribución uniforme).        */
    /* RING:   borde de disco de radio area[0], en el plano perpendicular
                a dir (o plano XY si dir es nula).                         */

/* ---- colisión con mundo: planos como dato (Doom/Quake punto-sólido) --- */
#define RLPT_MAX_PLANES 8
typedef struct {
    float n[3];              /* normal UNITARIA del plano                  */
    float d;                 /* n·p = d; el sólido está del lado -n        */
    float restitution;       /* 0 = desliza (v·n=0), >0 rebota             */
    float friction;          /* 0..1: la tangencial se reduce al contacto  */
    int   kill;              /* !=0: la partícula muere al tocar           */
} RLPT_Plane;

int RLPT_SetPlane(int slot, const RLPT_Plane *pl);  /* NULL limpia; 0=OK   */
int RLPT_PlaneCount(void);
```

`RLPT_SetEmitterPos` CAMBIA DE SEMÁNTICA (compatibilidad hacia atrás se
conserva: llamarlo mueve el emisor): guarda prev+curr y el spawn sale
interpolado entre ambos con la fracción del acumulador de caudal del
paso fijo (t=0 para bursts). Emisor quieto → idéntico al comportamiento
v0.3 (bit a bit cuando prev==curr).

## 2. Orden de actualización por paso fijo (determinista, §4.2 roadmap)

1. Spawn por caudal (escalado por calidad) — igual que v0.3.
2. Por partícula (recorrido inverso, swap-remove igual que v0.3):
   a. edad += dt; muerte por vida.
   b. gravedad del emisor.
   c. cadena de afectores DEL EMISOR por orden de slot 0..3.
   d. atractores GLOBALES por orden de slot 0..3 (v0.3, intactos).
   e. fricción base (drag) — DESPUÉS de afectores, como v0.3.
   f. integración de posición.
   g. colisión: planos por orden de slot 0..7; contacto =
      n·p < d + 1e-3 (cruce o reposo) → p se proyecta al plano,
      v_n = -v_n*restitution si entraba (si salía se conserva),
      v_t *= (1-friction); si kill, muere (swap-remove inmediato).
3. El RNG (xorshift32, semilla inyectable) es el ÚNICO generador; el
   consumo por spawn queda idéntico a v0.3 salvo formas nuevas, que
   consumen en orden fijo documentado en el código.

Invariantes que el oráculo verifica cada iteración de fuzz: vivas ≤
presupuesto; 0 ≤ age < life; sin NaN/inf (bit-pattern); tras el paso,
n·p ≥ d para todo plano no-kill (la proyección deja distancia 0); count
de afectores/planos consistente con los slots usados.

## 3. Estado y serialización para goldens

Snapshot byte a byte: pool P[1024] completo + P_n + E + E_used + E_acc +
A + A_used + A_n + planos + RNG + Acc + calidad/presupuesto. El golden
se produce con una guion fija de 3 emisores (uno en movimiento, uno con
vórtice, lluvia con plano que rebota) a 300 pasos fijos.

## 4. Límites

- Emisores 16 · afectores por emisor 4 · atractores globales 4 · planos 8.
- Pool 1024 (compilable a 10240 con -DRLPT_MAX_PARTICLES para el banco).
- Sin malloc en rutas de frame: todo estático (verificado con el
  oráculo 0-mallocs existente).

## 5. Presupuesto (roadmap §5, medido, no estimado)

| Cosa | Límite | Método |
|---|---|---|
| RLPT_Tick, 8000 vivas + afectores + planos | ≤ 0.80 ms (fila §5 particles+gvfx) | GT_Budget, banco -DRLPT_MAX_PARTICLES=10240, mediana de 1000 tandas, fecha en README |
| Tick con 240 vivas + 4 emisores (contrato v0.1) | ≤ 0.05 ms | se mantiene como check |

## 6. Errores como valores

- RLPT_SetAffector/SetPlane: -1 argumento inválido, 0 OK (nunca assert).
- RLPT_AffectorCount: -1 emisor inexistente.
- RLPT_GetParticle(i): NULL fuera de rango (igual que v0.3).

## 7. Qué NO hace (frontera, igual que REFERENCIAS)

- No física de cuerpos ni CCD: contacto punto-plano, sin fricción de
  rodadura ni rebote partícula-partícula.
- Sin emisores de malla (espera a gmesh, F1).
- Sin texturas ni sprites: círculos 2D / decisión del consumidor en 3D.

## 8. Plan de verificación (puertas 4-5)

- ../../../test/particles/test_f0.c con gtest de la casa: checks de números exactos para
  cada tipo de afector, formas, interpolación y planos (rebote exacto,
  deslizamiento, kill); golden byte a byte del snapshot; fuzz GT_Fuzz
  20k iteraciones con invariantes del §2; GT_Budget del §5; twin de
  determinismo (Init+replay del guion grabado → hash idéntico).
- Suite previa intacta: test_core 92/92, puente 7/7, atractores 15/15,
  ghost, demo raylib con captura y oráculo de píxeles.

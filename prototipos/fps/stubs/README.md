# STUBS locales del prototipo FPS (carril OMEGA)

Cada STUB implementa aquí, con contrato propio mínimo, una capacidad del
motor que aún no existe. Se sustituyen por el módulo real cuando ALFA/BRAVO
lo entregue. Nunca se implementa dentro de `modulos/` desde este carril.

| STUB | Capacidad del Manifiesto | Dónde vive hoy | Pedido a |
|---|---|---|---|
| A* sobre grid (`FP_Nav*` en `src/fps_core.c`) | F3 — IA: navegación por grid | `fps_core.c` | ALFA/BRAVO |
| LOS/raycast por DDA (`FP_MapLos`) | F2 — Raycasts/shapecasts | `fps_core.c` | ALFA/BRAVO |

Contrato propuesto para gnav (borrador, sujeto a la puerta de ALFA/BRAVO):

```c
/* gnav.h — propuesta OMEGA (prototipo fps) */
typedef struct GNav GNav;
int GNavInit(GNav*, const GMap* m);          /* m: grid de sólidos */
int GNavPath(GNav*, Vec2 from, Vec2 to, Vec2 path[], int max);
bool GNavLos(const GNav*, Vec2 a, Vec2 b);   /* o en gphys (F2) */
```

Demo de aceptación (F3 ya definida en el Manifiesto): "NPC persigue
evitando muros (A* sobre grid)" — esta demo headless la ejerce ya.

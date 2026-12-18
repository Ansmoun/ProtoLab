# REFERENCIAS — particles (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento (roadmap §3.1): qué se estudió, qué se ADOPTA,
qué se DESCARTA y por qué. Fichas del cuartel leídas en
`Central-/ordenes/ProtoLab/rescate/fichas/` (rutas y citas verificadas).

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `irrlicht/alfa-I1-particulas.md` (+ `alfa-AB-particles.md` que la consume) | taxonomía emitter/affector | **ADOPTAR 2 conceptos** (pendientes desde el A/B U70/U81) |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto, RNG con semilla por sistema | ADOPTAR (ya era columna vertebral; reforzado) |
| `idtech/alfa-T7-frame-memory.md` | presupuesto de frame, tope duro derivado del buffer | ADOPTAR (filosofía ya presente; se mide y publica) |
| `defold/bravo-D8-engine-loop.md` | presupuesto cerrado 2D | CONCEPTO (nuestro presupuesto duro ya lo cubre) |
| `love/bravo-L15-math.md`, `bravo-L20-randomgen.md` | RNG inyectable | ya adoptado en v0.1; nada nuevo |

## ADOPTA (con cita)

1. **Cadena de afectores componibles por emisor** — I1: "El afectador es
   otra interfaz de una operación: affect(now, array, count) ... se
   añaden/quitan en cadena vía addAffector (IParticleSystemSceneNode.h:147)".
   Traducción a ProtoLab: la cadena es DATO declarativo, no interfaz con
   callbacks (callbacks = punteros de función = estado no serializable ni
   determinista entre builds). Tipos iniciales: ATTRACT, VORTEX, DRAG por
   emisor, orden de slot fijo. El atractor GLOBAL v0.3 se conserva
   (compatibilidad y uso "clima del mundo").
2. **Interpolación de frame del emisor** — I1: "interpolación de frame del
   emisor (partículas 'globales' con interpolación entre transform del frame
   actual y el anterior)" (CParticleSystemSceneNode.cpp:670). Traducción:
   `RLPT_SetEmitterPos` guarda prev+curr y el spawn interpola con la
   fracción del acumulador de caudal: chorro suave cuando el emisor se
   mueve, sin dependencia de reloj de pared (determinista).
3. **Formas de emisión adicionales** — I1: 7 emisores; nosotros teníamos
   punto+caja. Se añaden ESFERA (superficie) y ANILLO (borde de disco)
   paramétricos: cierra 4/7 de la tabla de capacidades de la ficha alfa-AB
   sin pagar mesh-emitters que el presupuesto no necesita.
4. **Colisión con mundo por planos** — concepto Doom/Quake (punto contra
   sólido, sin física de cuerpos; el módulo no compite con gphys):
   planos con restitución/fricción/muerte, como DATO inyectado por el
   juego. La ficha T5 (interacciones) y el comentario del propio núcleo
   ("hook de Físicas: cuando exista se llamará por API") marcan el hueco.
5. **Tope duro + presupuesto medido y publicado** — I1: "TOPE DURO de
   16250 partículas para no pasar de 64k vértices"; T7: presupuesto de
   frame. El nuestro ya existía; ahora se mide contra el §5 del roadmap
   (≤ 0.80 ms con 8000 vivas) con gtest (GT_Budget) y fecha.

## DESCARTA (y por qué)

1. **Emisores de malla / malla animada (mesh/anim-mesh)** — I1: requieren
   muestreo de triángulos de un mesh por spawn: dependencia de gmesh que
   en F0 no existe y un coste por spawn que el presupuesto no pide.
   Re-evaluar en F1 cuando gmesh exista.
2. **Interfaz C++ con callbacks por afectores** (Irrlicht tal cual) —
   rompe determinismo serializable y el patrón de casa "todo estado es
   dato". Nuestra cadena es array de structs.
3. **Randomizer global del engine** (I1: "sin randomizer por sistema") —
   nosotros exigimos semilla inyectable por módulo (H2). Descartado.
4. **EPB con enumeración de flags de serialización** — sobre-ingeniería
   para un módulo sin serialización propia; el estado se vuelca para
   goldens vía struct plana.

## Qué NO hace este módulo (frontera)

- No es física de cuerpos (eso es gphys): la colisión es punto-plano
  barata, estilo época.
- No dibuja sprites con textura: la capa raylib dibuja círculos; el
  billboard con textura es decisión del consumidor (`RLPT_Pos3`).
- No decide presupuesto el consumidor: el pool y el techo son del módulo.

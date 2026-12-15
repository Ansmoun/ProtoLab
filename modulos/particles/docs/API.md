# API — Particulas (modulo 1)

Nucleo puro (`rlpt.h` / `rlpt_core.c`): C99, sin raylib, sin malloc,
determinista (xorshift32 con semilla inyectable + integracion a paso fijo).
Capa fina (`rlpt_raylib.h`): dibuja lo que el nucleo ya decidio.

## Ciclo de vida (init / tick por frame / shutdown)

```c
RLPT_Init(20261215u);        // semilla fija: mismo guion -> misma simulacion
// ... definir emisores, disparar bursts ...
RLPT_Tick(dt);               // UNA vez por frame (integra a paso fijo interno)
// ... leer RLPT_ParticleCount()/RLPT_GetParticle(i) y dibujar ...
RLPT_Shutdown();
```

## Emisores (dato, no codigo)

```c
RLPT_Emitter e = { 0 };
e.pos[0] = 480; e.pos[1] = 400;      // origen (2D usa x,y)
e.area[0] = 480.0f;                  // caja de emision: semi-extens (0 = punto)
e.dir[1] = -1.0f;                    // direccion base (se normaliza sola)
e.spread = 0.35f;                    // semi-apertura del cono en radianes
e.speed = 40.0f; e.speedJitter = 0.3f;
e.rate = 25.0f;                      // particulas/segundo (0 = solo bursts)
e.burst = 60;                        // particulas por RLPT_Burst()
e.life0 = 1.6f; e.life1 = 2.4f;      // vida aleatoria entre ambos
e.size0 = 6.0f; e.size1 = 26.0f;     // curva lineal de tamano por edad
e.col0[3] = 0.55f; e.col1[3] = 0.0f; // curva lineal de color RGBA 0..1
e.gravity[1] = 500.0f;               // fisica barata (sin colision)
e.drag = 1.5f;                       // friccion exponencial por segundo
e.maxLive = 160;                     // techo propio
int id = RLPT_AddEmitter(&e);        // id >= 0; -1 si RLPT_MAX_EMITTERS lleno
```

Maximos: `RLPT_MAX_EMITTERS` 16, `RLPT_MAX_PARTICLES` 1024 (pool estatico).

## Disparo, lectura y parametrizacion

```c
RLPT_Burst(id);                       // emite e->burst ya (impactos)
int n = RLPT_LiveCount();             // vivas ahora
const RLPT_Particle *p = RLPT_GetParticle(i);   // NULL fuera de rango
RLPT_ParticleSize(p, &size);          // curva evaluada en la edad actual
RLPT_ParticleColor(p, rgba);          // RGBA lerp col0->col1 por edad
RLPT_SetQuality(q);                   // 0..3: escala caudal y techo (25..100%)
RLPT_SetGlobalBudget(n);              // techo del pool vivo (tambien lo escala q)
int descartadas = RLPT_Dropped();     // spawns rechazados por presupuesto
RLPT_ReSeed(semilla);                 // resembrar en marcha (tests)
```

En la capa raylib: `RLPT_Draw2D(additive)` dibuja todas las vivas (2D,
circulos con la curva de tamano/color; `additive != 0` usa blending aditivo
para chispas). Para 3D el consumidor recorre `RLPT_GetParticle` y decide
billboard/textura el (el nucleo no sabe de blending ni de sprites).

## Compile-out

`-DRLPT_DISABLED` quita todo el modulo del binario (probarlo: `make ghost`).

## Errores comunes (aprendidos aqui)

1. **El caudal no es instantaneo**: `rate` se acumula a paso fijo
   (`RLPT_FIXED_DT` 1/120 s). Con rate 60/s y Tick(1/60) nace UNA particula
   por Tick, no dos — el acumulador suma 0.5 por paso.
2. **La vida cuenta pasos integrados**: una particula con vida 0.1 s vive
   11 pasos de 1/120 (nace, se integra 11 veces y muere en la 12a).
3. **La calidad no mata vivas**: `RLPT_SetQuality` solo escala spawns y
   techo NUEVOS; las ya nacidas viven su vida.
4. **`SetEmitterPos` pisa la posicion cada frame**: si mueves un emisor por
   frame, recuerda TODAS las componentes (x incluida), no solo el interruptor.
5. `RLPT_MoveShot`-style no-ops: ids invalidos son no-op seguros (testeados).

## Emisores: edición en vivo (v0.2)

```c
void  RLPT_RemoveEmitter(int id);                    // swap-with-last
void  RLPT_SetEmitterPos(int id, const float pos[3]); // pisa la pos CADA frame
int   RLPT_EmitterCount(void);
```

- `RemoveEmitter` invalida ids por swap: re-declarar o re-obtener ids después.
- `SetEmitterPos` es para emisores que se MUEVEN cada frame (cohetes,
  monsters); un emisor estático no necesita llamarla.

## Lectura fina y presupuesto (v0.2)

```c
float RLPT_ParticleT(const RLPT_Particle *p);  // edad normalizada 0..1
void  RLPT_SetDropped(int on);   // telemetría propia: cuenta descartes
```

- `ParticleT` alimenta curvas del consumidor (fade/scale custom) sin
  recalcular la edad.
- `SetDropped(1)`: con Telemetría conectada, los descartes por techo se
  cuentan en su propio canal (ver cuánto recorta tu presupuesto REAL).

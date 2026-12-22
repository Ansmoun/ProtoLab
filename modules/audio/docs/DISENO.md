# DISEÑO — audio v0.4.0 (pase F0, 2026-12-18, BRAVO)

Puerta 2 del testamento, ESCRITO ANTES DEL CÓDIGO. Base: v0.3 (buses con
rutas, oyente/espacial 2D/3D con fórmula exacta, robo por prioridad,
ducking con attack/release, playlist circular, cuantización PSG). Esta
unidad cierra la ficha F0 del catálogo §1.1: **música dinámica por capas**
y **efectos por bus** (la decisión del filtro; la aplicación es del
backend cuando el hardware lo exponga). C99 puro, sin malloc, tick
determinista.

## 1. Música dinámica por capas (FMOD/Wwise: el volumen como grafo)

```c
#define RLA_MAX_LAYERS 4
#define RLA_FADE_RATE 1.0f      /* recorrido completo del peso en 1 s */

void  RLA_SetLayers(int n);                  /* 0 = off (default)        */
int   RLA_Layers(void);
void  RLA_SetLayerWeight(int layer, float w);/* objetivo 0..1 (clamp)    */
float RLA_LayerWeight(int layer);            /* peso ACTUAL (fade)       */
int   RLA_PlayLayer(int bus, int layer, int priority, int loop, float gain);
```

- La capa vive en la VOZ (`int layer`, −1 = sin capa: gain de siempre).
- `RLA_Tick` funde cada peso actual hacia su objetivo a ritmo fijo
  (`step = RLA_FADE_RATE * dt`, clamp en el objetivo — misma aritmética
  de signo que el ducking ya testeado).
- El gain efectivo de una voz con capa multiplica
  `layerWeight[voice.layer]` (DESPUÉS del bus, ANTES del ducking:
  bus→capa→duck→espacial→cuantizar; el orden de multiplicación es parte
  del contrato y va testado con números exactos).
- Capa fuera de rango o capas no activadas ⇒ `RLA_PlayLayer` ignora la
  capa (voz normal, layer −1); `SetLayerWeight` inválido = no-op.
- La playlist (rotación) NO cambia: las capas son ortogonales.

## 2. Low-pass por distancia como DATO (deuda del ROADMAP propio)

```c
void RLA_SetDistanceFilter(int on);          /* default off              */
```

- `RLA_Eff` gana un campo: `int lowpass_q8;` (0 = filtrado total,
  255 = paso completo). El backend lo aplica cuando el driver exponga
  filtros; el DATO ya sale del núcleo (patrón decidir/aplicar, igual que
  gain/pan desde v0.1).
- Decisión exacta (con el filtro activado): `lp = (int)(255.0f * g_dist)`
  donde `g_dist` es el falloff espacial YA calculado (1−d/max con suelo
  minGain; 0 fuera de rango en LINEAR, minGain en CLAMPED). d=0 ⇒ 255,
  media distancia ⇒ 127 (truncado), fuera de rango LINEAR ⇒ 0.
- Con el filtro apagado (default): `lowpass_q8 = 255` SIEMPRE (compat:
  un backend que lo aplique no cambia nada).
- La voz 2D usa su distancia de eje x ya existente (misma fórmula).

## 3. Presupuesto propio (regla §5: medido, no estimado)

El catálogo asigna audio+gaudio3d ≤ 0.50 ms con 32 voces. Presupuesto
propio declarado y verificado con límite duro en el oráculo:

| Operación | Presupuesto | Condición |
|---|---|---|
| `RLA_Tick` completo | ≤ 0.0005 ms/tick | 32 voces, 4 capas, filtro on |
| `RLA_SetLayerWeight` | ≤ 0.0001 ms/op | 100k ops |

## 4. Oráculo (../../../test/audio/test_f0.c, estilo de la casa)

1. Capas: fade exacto (objetivo 1.0 desde 0.0: 4 ticks de 0.25 s llegan
   exactos; medio tick no pasa del objetivo), clamp de objetivos fuera
   de rango, capa inválida ignorada.
2. Voz con capa: gain efectivo = base × peso (números exactos con
   espacial desactivada: voz en el oyente, gain 1).
3. Orden de multiplicación: bus 0.5 × capa 0.5 × gain 1.0 = 0.25 exacto.
4. Low-pass: on → 255/127/0 según distancia (voz 3D a d=0, d=20,
   d=40 con maxDist 40); off → 255 siempre; LINEAR vs CLAMPED fuera de
   rango (0 vs minGain·255).
5. Capas + filtro + ducking juntos: un caso de integración exacto.
6. Presupuesto con límite duro (2 checks).
7. Golden FNV-1a de la traza canónica (byte a byte).

Suite v0.3 intacta (30+9+29+15 con ghost). Stub `-DRLA_DISABLED`
actualizado con el campo nuevo (ghost compila igual). ASan/UBSan en todo.

## 6. Síntesis code-first (extensión `rla_synth.h`)

API separada de la mezcla para no romper `rla.h` ni el backend:

```c
#define RLA_SYNTH_MAX_SAMPLES 22050
typedef struct {
    uint32_t sampleRate, count;
    int16_t pcm[RLA_SYNTH_MAX_SAMPLES];
} RLA_SynthClip;

int RLA_SynthSweep(RLA_SynthClip *clip, float durS, float f0, float f1,
                   RLA_SynthWave wave, float gain);
int RLA_SynthNoise(RLA_SynthClip *clip, float durS, float gain, uint32_t seed);
int RLA_SynthChime(RLA_SynthClip *clip, float durS, float freq, float gain);
int RLA_SynthWav(const RLA_SynthClip *clip, uint8_t *out, uint32_t cap);

typedef struct { float hitCooldown, dieCooldown, xpCooldown; } RLA_SfxLimiter;
void RLA_SfxTick(RLA_SfxLimiter *lim, float dt);
int  RLA_SfxAllow(RLA_SfxLimiter *lim, int kind); /* HIT/DIE/XP */
```

- Síntesis a 22050 Hz mono, PCM16, en buffer del caller: cero malloc.
- Sweep: frecuencia lineal f0→f1, oscilador sine/square/saw/triangle y
  envelope attack rápido + decay. Noise: LCG determinista con seed y
  envelope cuadrático. Chime: fundamental + armónico 1.5×.
- `RLA_SynthWav` emite RIFF/WAVE PCM16 little-endian con cabecera de 44
  bytes; cap insuficiente = error, sin escritura parcial.
- Limiter: `RLA_SfxTick(dt)` avanza cooldowns una vez por frame;
  `RLA_SfxAllow` acepta solo si el cooldown del evento está en 0 y lo
  fija a 0.045 s (HIT), 0.050 s (DIE) o 0.035 s (XP). Kinds inválidos =
  rechazo. No lee reloj: dt inyectado.

Verificación: counts exactos, deterministic byte a byte por seed,
header WAV y PCM exactos, cap insuficiente, limiter independiente por
evento, fuzz de parámetros con invariantes y ASan/UBSan.

## 5. Demo

`../../../examples/audio/demo.c` ("el laberinto sonoro") extendido: música de 2 capas
(calma/tensión) cuyo peso sigue al NPC (cerca → tensión sube), filtro
por distancia activado. La captura y el pixel_oracle existentes no
cambian (el estado visual es el mismo; lo audible no sale en el PNG).

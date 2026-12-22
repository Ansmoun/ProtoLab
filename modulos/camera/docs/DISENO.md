# DISEÑO — camera v0.4.0 (pase F0, 2026-12-18, BRAVO)

Puerta 2 del testamento, ESCRITO ANTES DEL CÓDIGO. Base: v0.3 (shots 2D/3D
con blend por corte, handheld, trauma shake, frustum OFFSET, órbita +
Environment + niebla/tonemap; rlc2 aparte para follow 2D con límites y
márgenes). Esta unidad cierra la ficha del catálogo §1.1: **cámaras de
juego (follow/shake/dolly), frustum completo, stacking**. Núcleo C99
determinista, sin malloc, sin raylib.

## 1. Follow 3D con amortiguación exponencial (S3/G4: por velocidad)

```c
void RLC_Follow3D(int id, const float t[3], float speed); /* speed>0; id -1 = off */
```

- El shot sigue al objetivo en el Tick (ANTES del blend/shake/handheld,
  que operan sobre la posición ya seguida): la posición del shot avanza
  `p += (t − p) · (1 − exp(−speed·dt))` por eje (amortiguación
  exponencial por velocidad, la fórmula de Godot G4; determinista con la
  libm de la plataforma, los tests comparan con la MISMA fórmula).
- `speed` = position_smoothing_speed de G4 (mayor = más rígido). Con
  dt=0 no avanza. Objetivo fuera de rango no se valida (son datos).
- `RLC_Follow3D(id, t, speed)` re-fija objetivo y velocidad; id −1
  apaga el follow del shot activo. Follow de un shot 2D = no-op.
- El dolly de la ficha ya existe (shots + blend por corte); el follow es
  la pieza que faltaba de la terna follow/shake/dolly.

## 2. Frustum completo: 6 planos consultables (requisito F1)

```c
/* out: 6 planos [a,b,c,d] con a²+b²+c²=1 (izq,der,abajo,arriba,near,far).
 * Devuelve el nº de planos (6) o 0 si la toma activa no es 3D. */
int RLC_Frustum(float out[6][4]);
/* clasificación de esfera: 1 dentro, 0 interseca, -1 fuera. */
int RLC_FrustumSphere(float x, float y, float z, float r);
```

- Construcción ANALÍTICA de la toma 3D activa (sin matrices): forward =
  target−pos normalizado, right = forward×up_mundo (0,1,0) normalizado,
  up = right×forward; half_v = tan(fov/2), half_h = half_v·(3/4) (aspecto
  4:3 de época, el mismo del render). Los 6 planos: laterales con
  normal = right±half_h·forward (y arriba/abajo con up±half_v·forward),
  near en −forward a d=0.1, far a d=100 (constants de época declaradas:
  RLC_NEAR 0.1f, RLC_FAR 100.0f).
- `RLC_FrustumSphere`: la esfera se clasifica con la distancia firmada
  al plano (d = a·x+b·y+c·z+d); fuera si algún d < −r; dentro si todo
  d > r; interseca en otro caso.
- Los offsets de frustum (S3, split-screen) NO alteran los planos: el
  offset desplaza la proyección, no el volumen de culling base (se
  documenta; gbatch cullea el volumen base).
- Solo tomas 3D: `RLC_Frustum` sobre toma 2D activa devuelve 0.

## 3. Stacking: N cámaras = N views ordenadas (S3/bgfx B2)

```c
typedef struct {
    int   id;                    /* shot                        */
    int   orden;                 /* menor = primero             */
    unsigned char vx8, vy8, vw8, vh8; /* viewport Q8 (0..255)    */
} RLC_StackEntry;

int RLC_StackPush(int id, int orden, unsigned char vx8, unsigned char vy8,
                  unsigned char vw8, unsigned char vh8);
int RLC_StackCount(void);
int RLC_StackAt(int i, RLC_StackEntry* out);  /* 1 ok, 0 fuera de rango */
void RLC_StackClear(void);
```

- Registro estable por inserción (insertion sort por `orden`, estable:
  empates conservan orden de push) — el backend itera UNA view por
  entrada; split-screen y render a textura caen del modelo (B2).
- `StackPush` valida id de shot existente y vw8/vh8 > 0 ⇒ si no,
  `0` sin insertar. Tope declarado RLC_MAX_STACK 8 (sin malloc: lleno
  ⇒ 0). `StackClear` no toca shots.

## 4. Presupuesto propio (regla §5: medido, no estimado)

El catálogo no asigna celda a camera (presentación, dentro del margen
3.6 ms). Presupuesto propio declarado y verificado con límite duro:

| Operación | Presupuesto | Condición |
|---|---|---|
| `RLC_Tick` con follow activo | ≤ 0.0005 ms/tick | 10k ticks |
| `RLC_FrustumSphere` | ≤ 0.0002 ms/op | 100k ops |
| `RLC_StackPush` (8 entradas) | ≤ 0.0001 ms/op | 100k ops |

## 5. Oráculo (../../../test/camera/test_f0.c, estilo de la casa)

1. Follow: avance exponencial exacto (1 tick dt=0.1, speed=10 ⇒ factor
   1−e⁻¹; comparación con expf del test, tol 1e-5), convergencia
   (10 ticks llega a < 1e-3 del objetivo), follow de shot 2D = no-op,
   id −1 apaga.
2. Frustum: cámara en origen mirando −Z, fov 90° ⇒ planos laterales a
   45° (a=±√2/2, c=∓√2/2), near/far exactos; esfera dentro/interseca/
   fuera en posiciones exactas; toma 2D ⇒ 0 planos.
3. Stacking: orden estable con empates, validaciones (id inexistente,
   vh8=0), tope 8, Clear.
4. Presupuesto con límite duro (3 checks; holgura ASan ×10 documentada).
5. Golden FNV-1a de la traza canónica (byte a byte).

Suite v0.3 intacta (38+26+11+41+7 + ghosts rlc/rlc2). ASan/UBSan en todo.

## 6. Demo

`../../../examples/camera/demo.c` extendido: modo follow (la cámara persigue al actor con
speed 4) y vista de split-screen declarada con 2 entradas de stack. La
captura y el pixel_oracle existentes no cambian (la geometría de la
escena es la misma; el follow mueve la CÁMARA, no el mundo dibujado en
--shot, que usa tomas fijas).

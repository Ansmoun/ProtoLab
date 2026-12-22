# ganchos — DISEÑO (puerta 2, contrato de la unidad F0)

Motor de puntos de enganche 2D/3D (roadmap F0, grupo 3). C99 puro, sin
dependencias, cero malloc tras `GA_Init`. Este documento fija el contrato
que el oráculo y el fuzz verifican; `docs/MOTOR.md` cuenta el PORQUÉ.

## API pública (contrato)

```c
/* ciclo de vida */
GAResult GA_Init(const GAConfig* cfg);   /* presupuestos: maxAnchors 0=128,
                                          * maxAttachments 0=128,
                                          * smoothDefaultRate 0=12.0 */
void      GA_Shutdown(void);

/* schema: declarar es crear; PADRES ANTES que hijos; el orden de
 * declaración ES el orden de resolución */
int GA_Define(const GADef* def);             /* id o -1 (GA_GetError) */
int GA_DefineAll(const GADef* defs, int n);  /* primer id o -1 */
int GA_Id(const char* nombre);               /* -1 si no declarado */
const char* GA_Name(int id);
int GA_Parent(int id);                       /* -1 si raíz */
int GA_Count(void);

/* transformada LOCAL: lectura y ajuste en caliente */
const GATransform* GA_GetLocal(int id);
GAResult GA_SetLocal(int id, const GATransform* t);

/* hospedadores: el motor alimenta CADA FRAME antes de GA_Resolve;
 * sin llamada, el hospedador queda en identidad */
GAResult GA_SetHostTransform(int hostId, const GATransform* world);

/* acoplamientos (slots múltiples por ancla) */
int GA_Attach(const GAAttachDef* def);   /* id o -1 (GA_GetError) */
GAResult GA_Detach(int attachId);
int GA_AttachmentsOf(int anchorId, int* outIds, int cap);

/* UNA pasada por frame: anclas en orden de declaración, luego
 * acoplamientos (RIGID exacto; SMOOTH damp exponencial + nlerp) */
void GA_Resolve(float deltaSeconds);

/* consulta O(1) del resultado cacheado */
const GATransform* GA_GetWorld(int anchorId);
const GATransform* GA_GetAttachWorld(int attachId);
void GA_Get2D(int anchorId, float* outX, float* outY, float* outRot,
              float* outScaleXY);

/* errores y stats */
GAResult GA_GetError(void);
const GAStats* GA_GetStats(void);   /* anchors, attachments, resolves,
                                     * lastResolveMs */
```

## Estructuras y límites

- `GADef`: nombre único (≤ 31 chars), `parent` (id de ancla u hospedador,
  -1 = raíz), transformada local (pos/rot/scale).
- `GAAttachDef`: nombre único, ancla destino, transformada local encima,
  `smooth` = `GA_RIGID | GA_SMOOTH`, `rate` (solo SMOOTH, 0 = defecto),
  `scaleMode` = `GA_SCALE_INHERIT | GA_SCALE_COMPENSATE`.
- Presupuestos FIJOS declarados en Init: agotado = `GA_ERR_FULL`, nunca se
  crece. Cero malloc tras Init (arrays pre-reservados).
- Ids ESTABLES: Detach no reordena ids de terceros (lápidas con
  reutilización de slot). Bug histórico cazado por el oráculo; el fuzz lo
  vigila.

## Determinismo (contrato de replay)

1. `GA_Resolve` es función PURA de: declaraciones + transformadas de
   hospedadores + `deltaSeconds`. Mismo input → mundiales bit a bit.
2. El damp de SMOOTH con `dt = 0` NO mueve nada (idempotencia del reloj;
   bug cazado: antes saltaba al objetivo).
3. La primera resolución de un SMOOTH salta al objetivo (sin barrido
   desde identidad).
4. Los fuzzers usan dt BINARIOS (1/64, 1/128): sin deriva FP en goldens.
5. Orden de resolución = orden de declaración (los padres se declaran
   antes; violarlo = `GA_ERR_ARG` honesto, nunca comportamiento oculto).

## Invariantes que el fuzz verifica por iteración (gtest)

- **Composición exacta**: para RIGID, `world(hijo) ==
  compose(world(padre), local(hijo))` recalculada con la matemática
  pública (`GA_QuatMul`, `GA_QuatRotate`).
- **Acoplamiento rígido exacto**: `attachWorld == anchorWorld ∘ local`.
- **SMOOTH congelado con dt=0**: la mundiale del acoplamiento no cambia.
- **Ids estables**: tras un Detach, los ids restantes siguen resolviendo
  y `GA_AttachmentsOf` cuenta consistente.
- **Cuaterniones unitarios**: |q| == 1 (±1e-5) tras cualquier operación.
- **Monotonía**: `stats->resolves` crece estrictamente con cada Resolve.

## Presupuesto (§5 del roadmap: Celeron 847, 16.6 ms/frame)

| Operación | Medido | Contrato |
|---|---|---|
| `GA_Resolve` 128 anclas en cadena + 128 acoplamientos | 0.0049 ms | ≤ 0.05 ms |
| `GA_Resolve` con presupuesto del fuzz (límite duro GT_Budget) | ver `../../../test/ganchos/ultima_corrida.log` | ≤ 0.05 ms |

El presupuesto es UN TEST: superarlo hace fallar el oráculo.

## Goldens

- `../../../test/ganchos/golden/fuzz_estado_v1.bin`: estado final del fuzz (stats +
  hash FNV-1a de las mundiales de anclas y acoplamientos) byte a byte.
  Regeneración explícita con `GT_UPDATE_GOLDEN=1` + `cmp`.

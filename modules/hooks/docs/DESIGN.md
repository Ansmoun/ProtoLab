# hooks — DISEÑO (puerta 2, contrato de la unidad F0)

Motor de puntos de enganche 2D/3D (roadmap F0, grupo 3). C99 puro, sin
dependencias, cero malloc tras `GH_Init`. Este documento fija el contrato
que el oráculo y el fuzz verifican; `docs/ENGINE.md` cuenta el PORQUÉ.

## API pública (contrato)

```c
/* ciclo de vida */
GHResult GH_Init(const GHConfig* cfg);   /* presupuestos: maxAnchors 0=128,
                                          * maxAttachments 0=128,
                                          * smoothDefaultRate 0=12.0 */
void      GH_Shutdown(void);

/* schema: declarar es crear; PADRES ANTES que hijos; el orden de
 * declaración ES el orden de resolución */
int GH_Define(const GHDef* def);             /* id o -1 (GH_GetError) */
int GH_DefineAll(const GHDef* defs, int n);  /* primer id o -1 */
int GH_Id(const char* nombre);               /* -1 si no declarado */
const char* GH_Name(int id);
int GH_Parent(int id);                       /* -1 si raíz */
int GH_Count(void);

/* transformada LOCAL: lectura y ajuste en caliente */
const GHTransform* GH_GetLocal(int id);
GHResult GH_SetLocal(int id, const GHTransform* t);

/* hospedadores: el motor alimenta CADA FRAME antes de GH_Resolve;
 * sin llamada, el hospedador queda en identidad */
GHResult GH_SetHostTransform(int hostId, const GHTransform* world);

/* acoplamientos (slots múltiples por ancla) */
int GH_Attach(const GHAttachDef* def);   /* id o -1 (GH_GetError) */
GHResult GH_Detach(int attachId);
int GH_AttachmentsOf(int anchorId, int* outIds, int cap);

/* UNA pasada por frame: anclas en orden de declaración, luego
 * acoplamientos (RIGID exacto; SMOOTH damp exponencial + nlerp) */
void GH_Resolve(float deltaSeconds);

/* consulta O(1) del resultado cacheado */
const GHTransform* GH_GetWorld(int anchorId);
const GHTransform* GH_GetAttachWorld(int attachId);
void GH_Get2D(int anchorId, float* outX, float* outY, float* outRot,
              float* outScaleXY);

/* errores y stats */
GHResult GH_GetError(void);
const GHStats* GH_GetStats(void);   /* anchors, attachments, resolves,
                                     * lastResolveMs */
```

## Estructuras y límites

- `GHDef`: nombre único (≤ 31 chars), `parent` (id de ancla u hospedador,
  -1 = raíz), transformada local (pos/rot/scale).
- `GHAttachDef`: nombre único, ancla destino, transformada local encima,
  `smooth` = `GH_RIGID | GH_SMOOTH`, `rate` (solo SMOOTH, 0 = defecto),
  `scaleMode` = `GH_SCALE_INHERIT | GH_SCALE_COMPENSATE`.
- Presupuestos FIJOS declarados en Init: agotado = `GH_ERR_FULL`, nunca se
  crece. Cero malloc tras Init (arrays pre-reservados).
- Ids ESTABLES: Detach no reordena ids de terceros (lápidas con
  reutilización de slot). Bug histórico cazado por el oráculo; el fuzz lo
  vigila.

## Determinismo (contrato de replay)

1. `GH_Resolve` es función PURA de: declaraciones + transformadas de
   hospedadores + `deltaSeconds`. Mismo input → mundiales bit a bit.
2. El damp de SMOOTH con `dt = 0` NO mueve nada (idempotencia del reloj;
   bug cazado: antes saltaba al objetivo).
3. La primera resolución de un SMOOTH salta al objetivo (sin barrido
   desde identidad).
4. Los fuzzers usan dt BINARIOS (1/64, 1/128): sin deriva FP en goldens.
5. Orden de resolución = orden de declaración (los padres se declaran
   antes; violarlo = `GH_ERR_ARG` honesto, nunca comportamiento oculto).

## Invariantes que el fuzz verifica por iteración (gtest)

- **Composición exacta**: para RIGID, `world(hijo) ==
  compose(world(padre), local(hijo))` recalculada con la matemática
  pública (`GH_QuatMul`, `GH_QuatRotate`).
- **Acoplamiento rígido exacto**: `attachWorld == anchorWorld ∘ local`.
- **SMOOTH congelado con dt=0**: la mundiale del acoplamiento no cambia.
- **Ids estables**: tras un Detach, los ids restantes siguen resolviendo
  y `GH_AttachmentsOf` cuenta consistente.
- **Cuaterniones unitarios**: |q| == 1 (±1e-5) tras cualquier operación.
- **Monotonía**: `stats->resolves` crece estrictamente con cada Resolve.

## Presupuesto (§5 del roadmap: Celeron 847, 16.6 ms/frame)

| Operación | Medido | Contrato |
|---|---|---|
| `GH_Resolve` 128 anclas en cadena + 128 acoplamientos | 0.0049 ms | ≤ 0.05 ms |
| `GH_Resolve` con presupuesto del fuzz (límite duro GT_Budget) | ver `../../../test/hooks/last_run.log` | ≤ 0.05 ms |

El presupuesto es UN TEST: superarlo hace fallar el oráculo.

## Goldens

- `../../../test/hooks/golden/fuzz_state_v1.bin`: estado final del fuzz (stats +
  hash FNV-1a de las mundiales de anclas y acoplamientos) byte a byte.
  Regeneración explícita con `GT_UPDATE_GOLDEN=1` + `cmp`.

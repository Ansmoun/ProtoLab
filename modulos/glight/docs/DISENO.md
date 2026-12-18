# glight — DISEÑO (puerta 2, ficha de creación del catálogo §6.10)

Contrato verificable del módulo. Fuente de verdad de la puerta 4: todo
lo de aquí se prueba con números o se marca como NO-objetivo.
`docs/REFERENCIAS.md` cita las fichas del cuartel que lo inspiran.

## Modelo

- **Almacén estático de 8 luces concurrentes** (array fijo del catálogo,
  sin malloc tras Init). Cada luz es UNA de tres clases:
  - `GLT_DIRECTIONAL`: dirección (unitaria, validada), iluminancia en
    lux, color. Sin atenuación por distancia (el sol).
  - `GLT_POINT`: posición, intensidad en candelas, radio de influencia.
    Atenuación física: inversa del cuadrado con epsilon de distancia
    (nunca divide por cero) y VENTANADO al radio (a r la contribución
    es exactamente 0 — la esfera de influencia NO es infinita).
  - `GLT_SPOT`: como point + cono con cosenos inner/outer y falloff
    suave entre ambos; dirección unitaria validada.
- **CONTRATO DE IDS**: `GLT_Add` devuelve el ÍNDICE del hueco (0..7);
  `GLT_Remove` es swap-with-last y los ids son índices invalidables
  (el mismo contrato documentado de gworld/texturas — el fuzz lo
  modela exactamente). -1 = lleno o argumento inválido.
- **Validación honesta**: dirección nula rechazada (normalización por
  el propio módulo), radio <= 0 rechazado, `cosOuter > cosInner`
  rechazado, tipo malo rechazado — errores como valores (`GLT_ERR_ARG`),
  jamás corromper el almacén.
- **Estado derivado puro**: `GLT_Eval(luz, punto)` devuelve la
  irradiancia escalar que la luz deposite en ese punto del mundo
  (lux; la inversa-cuadrado puede SUPERAR la intensidad de la luz a
  distancias < 1 — es física, no bug; el ventanado la acota a 0 en el
  radio) — función PURA del estado, base del oráculo y del fuzz.
  El COLOR de la luz no entra en Eval (escalar por diseño): el
  producto por color lo hace el consumidor (rl3d).
- **Contadores** `GLT_Stats`: asignaciones, liberaciones, evaluaciones.

## API pública (contrato — src/glight.h)

```c
int  GLT_Init(void);            /* 0 ok; idempotente-safe con Shutdown */
void GLT_Shutdown(void);
int  GLT_Add(const GLLight *l);            /* índice 0..7, -1 lleno/arg */
int  GLT_Count(void);
const GLLight *GLT_Get(int id);
int  GLT_Set(int id, const GLLight *l);    /* edición en vivo validada */
void GLT_Remove(int id);                   /* swap-with-last */
float GLT_Eval(int id, float x, float y, float z);  /* contribución */
int  GLT_EvalAll(float x, float y, float z, float *out, int cap);
                                           /* escribe min(count, cap);
                                              out NULL o cap<=0 => 0 */
const GLTStats *GLT_Stats(void);
const char *GLT_GetError(void);
```

| Operación | Éxito | Fracasos |
|---|---|---|
| `GLT_Add` | índice 0..7 | -1 (lleno, ARG por validación) |
| `GLT_Set` | 0 | ARG (id/valores) |
| `GLT_Eval` | irradiancia >= 0 | 0 si id malo (contribución nula documentada) |
| `GLT_EvalAll` | cuántas escribió | escribe min(count, cap), jamás pasa de cap |

## Estructuras y límites (sin malloc tras Init)

- 8 luces × ~64 bytes = almacén fijo en estáticos. Cero malloc en el
  camino caliente; `GLT_Init` no reserva nada dinámico.
- Máximo 8 luces activas: `GLT_Add` con las 8 ocupadas = -1 (el
  consumidor libera o prioriza — presupuesto §5 del testamento).

## Determinismo (contrato de la casa)

- El orden de iteración es por ÍNDICE de asignación (0..7): dos mundos
  con la misma secuencia de llamadas producen las mismas contribuciones
  bit a bit (float IEEE-754 determinista, sin trascendentes — la
  atenuación usa solo +,*,/ y ventanado cuadrático).
- `GLT_Eval` es función pura: mismo (id, punto) → mismo float, sin
  estado oculto ni reloj.

## Presupuesto (verificado con límite duro en el oráculo)

- GLT_EvalAll sobre 8 luces ≤ 0.005 ms (límite duro del oráculo y del
  README; miles de vértices por frame caben en el presupuesto §5 de
  render, con holgura ASan documentada al medir).
- Los números medidos quedan en tests/ultima_corrida.log.

## Verificación (puerta 4)

- Oráculo gtest (`tests/test_glight.c`): validación de los tres tipos,
  atenuación exacta en puntos calibrados (d=r/2, r, >r), ventanado
  exacto en el radio, cono spot (dentro/entre/outside), límites sin
  malloc, errores como valores, contrato swap-with-last.
- Golden byte a byte: contribuciones de una escena fija volcadas a
  disco (`tests/golden/`).
- Fuzz gtest (≥10k ops): add/remove/set con modelo de estado espejo
  (incluye reasignación swap-with-last) + invariantes por iteración
  (Eval puro ×2, contribuciones no negativas e idénticas al modelo;
  pueden superar la intensidad a d<1 por la inversa-cuadrado, con
  ventanado exacto en r).
- Presupuesto con GT_Budget.

## Qué NO hace glight

- No toca la GPU ni compila shaders (capa fina del host en rl3d).
- No calcula sombras (gshadows, F3) ni IBL/probes con imagen (techo).
- No posee materiales ni superficies (gmat/rl3d).
- No crece más allá de 8 luces: el techo es el presupuesto §5.

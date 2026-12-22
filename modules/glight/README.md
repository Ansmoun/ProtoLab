# glight — forward 8 luces (F1 #6, catálogo §6.10)

Almacén estático de **8 luces concurrentes** (direccional, punto, spot)
con semántica fotométrica y **estado derivado puro**: el módulo NO toca
la GPU — expone la contribución de cada luz en cualquier punto del
mundo (`GLT_Eval`/`GLT_EvalAll`) para que el renderizador la consuma
(shaders, software raster, pruebas). C99, cero malloc tras Init,
determinista bit a bit.

## Por qué existe

F1 del testamento pide iluminación forward con 8 luces concurrentes.
glight es el **modelo de datos + física de la luz**, separado a propósito
del backend: la misma escena de luces alimenta el rasterizador software
de la demo, un shader de raylib, o el oráculo determinista de gtest.

## Modelo fotométrico (docs/REFERENCIAS.md, filament F2)

- `GLT_DIRECTIONAL` (sol): irradiancia constante = `lux`, sin caída.
- `GLT_POINT`: `E = candela · w(d) / (d² + 1e-4)` con
  `w(d) = max(0, 1 − (d/r)²)` — **inversa del cuadrado** con epsilon
  (nunca divide por 0) y **VENTANADO**: a `d = r` la contribución es
  exactamente 0 (la esfera de influencia NO es infinita).
- `GLT_SPOT`: point × falloff de cono en coseno entre `cosOuter` y
  `cosInner` (`cosInner == cosOuter` ⇒ escalón exacto).
- `GLT_Eval` devuelve **irradiancia**: a `d < 1` puede SUPERAR la
  intensidad de la luz — es física (inversa-cuadrado), no bug.

## Ejemplo que compila

```c
#include "glight.h"
#include <stdio.h>

int main(void)
{
    GLT_Init();

    GLLight sol = {0};
    sol.type = GLT_DIRECTIONAL;
    sol.dy = -1.0f;          /* el módulo normaliza al validar */
    sol.lux = 3.0f;
    GLT_Add(&sol);

    GLLight lampara = {0};
    lampara.type = GLT_POINT;
    lampara.candela = 40.0f; /* candelas */
    lampara.radius = 3.0f;   /* radio de influencia (ventanado) */
    GLT_Add(&lampara);

    float out[GLT_MAX_LIGHTS];
    int n = GLT_EvalAll(1.0f, 0.5f, 0.0f, out, GLT_MAX_LIGHTS);
    for (int i = 0; i < n; i++)
        printf("luz %d -> %.4f lux\n", i, out[i]);
    /* luz 0 -> 3.0000 (sol, sin caída) */
    /* luz 1 -> 27.5534 (d≈1.118: inversa-cuadrado + ventanado) */
    GLT_Shutdown();
    return 0;
}
```

Compilación (desde `modules/glight`):

```sh
cc -std=c99 -Isrc ejemplo.c src/glight_core.c -lm -o ejemplo
```

## API (contrato completo en `docs/DISENO.md`, header `src/glight.h`)

| Función | Éxito | Fracaso |
|---|---|---|
| `GLT_Add(const GLLight*)` | índice 0..7 | -1 (8 ocupadas o validación) |
| `GLT_Set(id, const GLLight*)` | `GLT_OK` | `GLT_ERR_ARG` (id/valores) |
| `GLT_Remove(id)` | swap-with-last | no-op si id malo |
| `GLT_Eval(id, x, y, z)` | irradiancia ≥ 0 | 0 (id malo, documentado) |
| `GLT_EvalAll(x,y,z,out,cap)` | cuántas escribió | jamás pasa de `cap` |

**Contrato de ids**: los ids son ÍNDICES; `GLT_Remove` hace
swap-with-last y los ids posteriores se reasignan (mismo contrato
documentado de gworld/texturas; el fuzz lo modela exactamente).

**Validación honesta**: tipo malo, lux/candela negativos, radio ≤ 0,
dirección nula, `cosOuter > cosInner` → `GLT_ERR_ARG`/`-1` sin corromper
el almacén; diagnóstico en `GLT_GetError()`. BUG de puerta 4 corregido:
`GLT_Add(NULL)`/`GLT_Set(NULL)` desreferenciaban antes de validar (SEGV
señalado por ASan) — null-check antes de copiar, con checks de regresión.

## Presupuesto medido (puerta 5)

| Medición | Número | Límite duro (oráculo) |
|---|---|---|
| `GLT_EvalAll` 8 luces, gcc -O2, método de la casa (bucle cerrado, 10 000 pasos, mín-muestras GT_Budget) | **0.000019–0.000022 ms** | 0.005 ms |

Fecha de medición: **2026-12-19** (sandbox, gcc -O2; bajo ASan 0.00008 ms,
×56 de margen, patrón texturas/gworld documentado). Cada llamada
`GLT_Eval` es O(1) con solo `+`, `*`, `/` y una `sqrtf` IEEE — sin
trascendentes, determinista bit a bit. Números en `../../test/glight/ultima_corrida.log`.

## Verificación (puerta 4) y demo (puerta 7)

- **Oráculo gtest 62 checks** (atenuación calibrada, ventanado exacto,
  cono con falloff y escalón, validación sin corromper, swap-with-last,
  EvalAll con cap, determinismo) + **fuzz 12k** con modelo de estado
  espejo + 3 goldens byte a byte (`../../test/glight/golden/`).
- **Demo headless** (`make demo`): 9 fases, sale 0 solo si todas pasan;
  corre en cualquier sandbox sin ventana. H2 ×2 incluido.
- **Demo visual autónoma** (`make shot`): rasterizador software PROPIO
  en C99 puro (sin raylib, sin X11, PNG con deflate stored) que pinta
  las contribuciones REALES de `GLT_EvalAll` en 3 paneles — point con
  círculo de ventanado, spot con bordes de cono, direccional constante —
  más HUD con las 3 barras de contribución en el punto sonda. H2 ×2:
  dos rasterizados comparados byte a byte antes de escribir.
  Evidencia: `../../examples/glight/captura_final.png` + `../../test/glight/pixel_oracle.py`
  (14 checks: perfil de caída monótono, corte exacto en r, cono visible,
  plano constante, barras ordenadas) + `../../test/glight/ultima_corrida.log`.
  100 % reproducible en este sandbox: `make shot`.

```sh
make test   # oráculo 62 + fuzz 12k + goldens + presupuesto
make demo   # 9 fases headless
make shot   # captura + oráculo de píxeles
make asan   # todo lo anterior bajo ASan+UBSan
```

## Decisiones de diseño y límites

- **Escalar, no RGB**: `GLT_Eval` devuelve irradiancia escalar; el
  producto por color lo hace el consumidor. Mantiene el núcleo puro y
  el oráculo exacto.
- **8 luces fijas** (array del catálogo §6.10): `GLT_Add` llena = -1; el
  consumidor prioriza (Select por contribución I/d² — ver LECCIONES). No
  crece: el techo es el presupuesto §5 del testamento.
- **Sin GPU/sombras/probes**: capa fina del host; sombras = gshadows
  (F3), IBL = techo. No posee materiales (gmat/rl3d).
- **Errores como valores**, sin exit ni asserts; sin malloc tras Init
  (almacén estático de 8 × ~64 bytes).

## Créditos

Conceptos (no código): Filament (unidades fotométricas lux/candela,
epsilon y ventanado), Doom 3 (luces como datos del mundo), bgfx (array
fijo de luces como uniform, orden determinista), id Tech (dominio: las
luces no poseen materiales). Detalle y descartes en `docs/REFERENCIAS.md`.

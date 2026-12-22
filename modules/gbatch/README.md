# gbatch — batching + frustum culling + orden estable (F1 #5)

Módulo nuevo del catálogo §6.10 (fase F1). Asignador de lotes del render
forward: recibe drawables candidatos por frame (`GBA_Add`), los culla
contra un frustum de 6 planos (`GBA_Build`, contrato
`camera::RLC_Frustum`), los ordena por (material, textura) con LSD radix
estable de enteros (contrato bgfx B2) y emite lotes que minimizan
cambios de estado, marcando instanciado el lote que comparte mesh.
C99 puro, cero malloc tras Init, determinista byte a byte.

- Diseño completo (puerta 2): `docs/DISENO.md`
- Referencias del cuartel (puerta 1): `docs/REFERENCIAS.md`
- Verificación (puerta 4): `../../test/gbatch/test_gbatch.c` + `../../test/gbatch/fuzz_gbatch.c`
- Demo autónoma (puerta 7): `../../examples/gbatch/demo_gbatch.c`

## Ejemplo de uso (compila y corre: `make ejemplo`)

```c
#include "gbatch.h"

int main(void)
{
    GBA_Init();

    GBA_BeginFrame();                 /* presupuesto POR FRAME (T7) */
    GBADrawable d = {0};
    d.x = 0; d.y = 0; d.z = 0;        /* centro de la esfera envolvente */
    d.radius = 1.0f;
    d.material = 1; d.texture = 2; d.mesh = 7;
    GBA_Add(&d);
    d.x = 5; d.material = 1; d.texture = 2; d.mesh = 7;
    GBA_Add(&d);
    d.x = 20; d.material = 3; d.texture = 0; d.mesh = 1; /* fuera */
    GBA_Add(&d);

    float planes[GBA_PLANES][4] = {   /* camera::RLC_Frustum (|n|=1) */
        { 1, 0, 0, 10}, {-1, 0, 0, 10}, { 0, 1, 0, 10},
        { 0,-1, 0, 10}, { 0, 0, 1, 10}, { 0, 0,-1, 10}
    };
    GBA_Build(planes);

    const uint32_t *ord = GBA_Order();  /* orden final estable */
    for (int b = 0; b < GBA_BatchCount(); b++) {
        GBABatch bt;
        GBA_GetBatch(b, &bt);
        /* bt.instanced: lote de UN mesh => 1 draw call con bt.count */
        for (uint32_t k = 0; k < bt.count; k++)
            draw(bt.material, bt.texture, escena[ord[bt.first + k]]);
    }
    GBA_Shutdown();
    return 0;
}
```

Salida verificada con el oráculo: 2 drawables visibles (id 0 e id 1) en
1 lote instanciado de mesh 7 + 1 drawable culleado;
`GBA_Stats()->drawCalls == 1`.

## Presupuesto medido (puerta 5, §5)

| Operación | Medición 2026-12-18 (gcc -O2, min de 1000 muestras) | Límite §5 |
|---|---|---|
| `GBA_Build` completo (culling + 2 pasadas radix + lotes) con 10 000 drawables | **0.14 ms** | ≤ 1.00 ms |
| `GBA_BeginFrame` (reset por frame) | 0.000001 ms | ≤ 0.05 ms |

Holgura ×7. Límite duro en el oráculo (`GT_Budget`); bajo ASan el límite
se relaja ×4 con nota impresa (precedente de la casa goctree/texturas).

## Verificación

```sh
make test    # oráculo gtest (20216 checks) + fuzz 12000 frames + goldens
make asan    # ASan+UBSan sobre oráculo + fuzz
make demo    # demo autónoma 6 fases (--auto) con H2 ×2
make shot    # captura ../../examples/gbatch/captura_final.png
python3 ../../test/gbatch/pixel_oracle.py ../../examples/gbatch/captura_final.png
```

Evidencia commiteada: `../../test/gbatch/ultima_corrida.log` (fecha + resumen),
`../../test/gbatch/golden/frame_v1.bin`, `../../test/gbatch/golden/fuzz_frame_v1.bin` (regen ×2
byte a byte), `../../examples/gbatch/captura_final.png` + oráculo de píxeles.

## Decisiones de diseño (resumen; detalle en docs/DISENO.md)

- **Clave de orden de 48 bits** `material | textura | seq` con LSD radix
  de DOS pasadas (bgfx B2): el orden de salida es estable y función pura
  de la entrada; sin comparadores ni punteros.
- **Culling por primer plano que excluye** con esferas (contrato camera):
  `dist < -radius` fuera; dentro e interseca sobreviven.
- **Presupuesto POR FRAME** (id Tech 4, T7): `BeginFrame` reinicia tabla,
  lotes y stats; `Add` tras `Build` sella el frame (ERR_STATE); `Build`
  es idempotente (×2 = mismo resultado byte a byte).
- **Instancing como techo**: lote con mesh común = 1 draw call
  conceptual con `count` instancias (verificado con 10k del mismo mesh).

## Límites conocidos

- 16 384 drawables y 512 lotes por frame (máximos fijos estáticos);
  overflow de lotes = `GBA_ERR_FULL` sin descartes silenciosos.
- `material`/`texture` caben en 16 bits (validado en `GBA_Add`).
- No renderiza, no lleva matrices por instancia, no ordena
  transparentes por profundidad, no hace PVS/occlusion (techo F1
  posterior), single-hilo.

## Créditos

Adopción de CONCEPTO únicamente (sin código): bgfx (BSD-2, SortKey/radix
y stats), id Tech 4 y Quake (GPL, lectura-concepto: memoria de frame y
buffers estáticos), Godot (MIT, políticas de orden), Handmade Hero
(determinismo). Detalle y citas: `docs/REFERENCIAS.md`.

## Bridge con gmesh

`../../test/gbatch/test_bridge_gmesh.c` crea dos cajas con `GME_KitBox`, las fusiona
con `GME_KitMerge` y verifica que `gbatch` las instancia en un solo lote
(`drawCalls = 1`). Se ejecuta con `make test` y `make asan`.

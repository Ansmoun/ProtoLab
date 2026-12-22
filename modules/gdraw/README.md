# gdraw — debug draw con presupuesto por frame (F2 #8)

Módulo nuevo del catálogo §6.10 (fase F2). Cola de primitivas de
depuración: líneas, AABB, OBB, esferas wireframe y texto flotante como
PRIMITIVAS CANÓNICAS (una esfera = 1 prim; la expansión a segmentos es
del consumidor, no del módulo). Techo de la ficha: **persistente vs
instantáneo** — las instantáneas mueren en `GDR_BeginFrame`, las
persistentes sobreviven con **id estable** hasta `GDR_Borra`.
Presupuesto POR FRAME (id Tech 4, T7; §5/F2: 0.3 ms). C99 puro, cero
malloc tras Init, determinista byte a byte.

- Diseño completo (puerta 2): `docs/DISENO.md`
- Referencias del cuartel (puerta 1): `docs/REFERENCIAS.md`
- Verificación (puerta 4): `../../test/gdraw/test_gdraw.c` + `../../test/gdraw/fuzz_gdraw.c`
- Demo autónoma (puerta 7): `../../examples/gdraw/demo_gdraw.c`

## Ejemplo de uso

```c
#include "gdraw.h"

int main(void)
{
    GDR_Init();

    GDR_BeginFrame();                 /* presupuesto POR FRAME (T7) */

    /* instantáneas: mueren en el próximo BeginFrame */
    GDR_Linea(0, 0, 0, 5, 0, 0, 255, 0, 0);
    GDR_AABB(-1, -1, -1, 1, 1, 1, 0, 255, 0);
    GDR_Esfera(0, 2, 0, 1.0f, 16, 0, 128, 255);
    GDR_Texto(0, 3, 0, "spawn", 255, 255, 0);

    /* persistentes: sobreviven con id estable */
    float ejes[9] = { 1,0,0, 0,1,0, 0,0,1 };
    int id = GDR_OBBP(10, 0, 0, 1, 1, 1, ejes, 255, 128, 0);
    GDR_LineaP(10, -2, 0, 10, 2, 0, 255, 128, 0);
    GDR_BeginFrame();                 /* las instantáneas mueren aquí */
    GDR_Borra((uint32_t)id);          /* baja la OBB persistente */

    for (int i = 0; i < GDR_Count(); i++) {
        GDRPrim p;
        GDR_GetPrim(i, &p);           /* persistentes primero, orden de alta */
        /* expandir p a triángulos/segmentos y dibujar: trabajo del
         * consumidor, no del módulo */
    }
    GDR_Shutdown();
    return 0;
}
```

Salida verificada con el oráculo: tras el `BeginFrame` queda 1 prim
(la línea persistente; la OBB fue borrada por id), `GDR_Count() == 1`.

## Presupuesto medido (puerta 5, §5)

| Operación | Medición 2026-12-18 (gcc -O2, min de 1000 muestras) | Límite §5 |
|---|---|---|
| Carga completa 800 prims (altas + validación, frame completo) | **0.013 ms** | ≤ 0.30 ms |
| `GDR_BeginFrame` (reset por frame) | 0.000002 ms | ≤ 0.02 ms |

Holgura ×23. Límite duro en el oráculo (`GT_Budget`); bajo ASan el
límite se relaja ×4 con nota impresa (precedente de la casa
goctree/texturas).

## Verificación

```sh
make test    # oráculo gtest (4205 checks) + fuzz 12000 iteraciones + goldens
make asan    # ASan+UBSan sobre oráculo + fuzz
make demo    # demo autónoma 6 fases (--auto) con H2 ×2
make shot    # captura ../../examples/gdraw/captura_final.png
python3 ../../test/gdraw/pixel_oracle.py ../../examples/gdraw/captura_final.png
```

Evidencia commiteada: `../../test/gdraw/ultima_corrida.log` (fecha + resumen),
`../../test/gdraw/golden/pool_v1.bin`, `../../test/gdraw/golden/fuzz_pool_v1.bin` (regen ×2
byte a byte), `../../examples/gdraw/captura_final.png` + oráculo de píxeles.

## Decisiones de diseño (resumen; detalle en docs/DISENO.md)

- **Prims canónicas, no líneas expandidas** (godot G3/G13): esfera con
  `segmentos` lados es UNA prim; el consumidor expande. Pool de 4096
  alcanza para escenas de debug reales.
- **Dos regiones contiguas** en un pool estático: persistentes al
  frente (orden de alta ESTABLE), instantáneas detrás. `GDR_Borra`
  compacta por desplazamiento (los ids viven en la prim, el índice de
  recorrido NO es el id).
- **Presupuesto POR FRAME** (T7): `BeginFrame` limpia instantáneas y
  stats de frame; los totales `addedTotal/droppedTotal` sobreviven y
  quedan FUERA de los goldens (lección H2 de OMEGA).
- **Errores como valores** (`GDR_OK/ERR_ARG/ERR_FULL`), validación
  honesta: NaN/inf, ejes OBB con |n|=1, segmentos [3,64], color 0..255,
  texto truncado a 31 + memset. Pool lleno = `ERR_FULL` con `dropped`
  contado como valor, nunca silencio.
- **Determinismo**: goldens binarias campo a campo sin padding;
  `depthTest` es documento para el consumidor (0 por defecto).

## Límites conocidos

- 4096 prims por frame (pool fijo estático); lleno = `ERR_FULL` +
  contador, sin descartes silenciosos.
- Texto inline de 31 chars; no hay fuentes ni medición (eso es del
  consumidor).
- No renderiza, no ordena por profundidad, no agrupa por material (eso
  es gbatch), single-hilo.

## Créditos

Adopción de CONCEPTO únicamente (sin código): Godot (MIT, prims
canónicas y lifecycle de debug draw), id Tech 4/Quake (GPL,
lectura-concepto: memoria de frame), bgfx (BSD-2, transitorios por
frame), Handmade Hero (determinismo). Detalle y citas:
`docs/REFERENCIAS.md`.

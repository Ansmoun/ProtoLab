# ProtoLab — gtest (módulo 35, F0 #2: framework de verificación de la casa)

UNA API para TODOS los oráculos de ProtoLab: checks exactos, goldens
byte a byte, fuzz determinista por semilla y presupuestos con límite
duro. Un check fallido CONTABILIZA (jamás `exit()`); el proceso decide
al final. C99 puro, sin dependencias, sin malloc en checks.

## En 15 líneas

```c
#include "gtest.h"

int main(void) {
    GTTester* t = GT_New("mi-modulo oráculo");

    GT_CheckEqU64(t, GPK_Count(p), 8, "entradas del paquete");
    GT_CheckEqF64(t, coste_ms, 0.0, 0.05, "coste por tick");  /* eps explícito */
    GT_CheckBytes(t, foto, golden, sizeof(foto), "estado gemelo");

    GT_Fuzz(t, "fifo", 0xC0FFEEu, 50000u, mi_propiedad, &ctx); /* >=10k */
    GT_Budget(t, "100 checks", medido_ms, 1.0);   /* superarlo = fallo */
    GT_Golden(t, "../../test/gtest/golden/estado_v1.bin", foto, sizeof(foto));

    GT_Summary(t);                 /* "mi-modulo oráculo: N checks, M fallos" */
    GT_Free(t);
    return GT_ExitCode(t);         /* 0 verde, 1 con fallos */
}
```

## Las cuatro herramientas (protocolo exacto)

| Herramienta | Contrato |
|---|---|
| Checks | `GT_CheckEqU64/I64/F64/Bytes` — exactos; `F64` exige eps > 0 (near sin eps explícito es fallo de protocolo) |
| Goldens | `GT_Golden`/`GT_GoldenText` — con `GT_UPDATE_GOLDEN=1` escriben; si no, comparan byte a byte y reportan el primer offset divergente |
| Fuzz | `GT_Fuzz` — LCG32 propio (misma semilla → mismos casos); < 10000 iteraciones es FALLO por diseño |
| Presupuesto | `GT_Budget` — medido (`GT_NowMs`, CLOCK_MONOTONIC) vs límite duro; superarlo = check fallido |

Comparación de runs (replay determinista): `GT_Hash` (FNV-1a 64) sobre
el estado serializado + `GT_CheckEqHash`.

## Compilar y verificar

```sh
make test          # oráculo 7/7 (dogfood: el framework se prueba a sí mismo)
make asan          # ASan+UBSan limpio
make determinista  # dos corridas byte a byte (regresión del bug de punteros)
make golden        # regenerar goldens (GT_UPDATE_GOLDEN=1; el par revisa el diff)
make glshot        # demo visual + captura + oráculo de píxeles
```

## Presupuesto medido (puerta 5)

100 checks de `GT_CheckEqU64` = **0.0001 ms** (medido 2026-12-17,
CLOCK_MONOTONIC, 200 muestras × 100 checks; límite duro 1.0 ms en el
oráculo F5). El framework es despreciable frente al presupuesto de
frame de 16.6 ms: verificar no cuesta frame.

## Estado

v0.1.0 (F0, 8 puertas en curso — auditoría entre pares pendiente):
ver `ESTADO.md`. Diseño completo en `docs/DISENO.md`, referencias en
`docs/REFERENCIAS.md`.

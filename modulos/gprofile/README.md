# gprofile — profiler de zonas jerárquicas (ficha catálogo §6.10 #7, F2)

Módulo de ProtoLab: zonas jerárquicas Begin/End con presupuesto, top-10 por
tiempo exclusivo (self) y overlay de texto determinista. C99, **cero malloc**,
un hilo, errores como valores. Contrato completo: `docs/DISENO.md` (leer antes
de usar). Ficha de origen: roadmap §6.10 #7 — mínimo: zonas jerárquicas +
top-10 + overlay; techo (no implementado): flame graph textual, golden de
perfil largo.

## Ejemplo compilable

```c
#include "gprofile.h"

void juego_frame(void)
{
    GFP_FrameBegin();

    GFP_Begin("fisica");
    /* ...simulacion... */
    GFP_End();

    GFP_Begin("render");
    GFP_Begin("sombras");
    /* ...pase de sombras... */
    GFP_End();
    /* ...resto del render... */
    GFP_End();

    GFP_FrameEnd();   /* aqui se calculan los self: total - hijos */

    char rep[4096];
    if (GFP_Report(rep, sizeof rep) > 0)
        fputs(rep, stderr);   /* overlay: self DESC, nombre ASC en empate */
}
```

Compilar: `cc -O2 -std=c99 -Isrc ejemplo.c src/gprofile_core.c` (sin
dependencias; solo libc/POSIX para el reloj de plataforma). El reloj es
inyectable (`GFP_SetClock`) para pruebas deterministas.

## Límites

- 64 zonas nombradas (internado, tabla fija), 32 de profundidad de pila.
- Nombres hasta 31 caracteres. Sin malloc en ningún camino.
- Un hilo (el del juego). GFP_Report es puro: no muta estado.

## Presupuestos medidos (GT_Budget, gcc -O2, 2026-12-18)

| Operación | Medido | Límite duro |
|---|---|---|
| par Begin+End (zona hoja) | 0.0001 ms | ≤ 0.0005 ms |
| GFP_FrameEnd con 64 zonas | ~0.001 ms | ≤ 0.002 ms |
| GFP_Report (64 zonas) | 0.0086–0.0141 ms | ≤ 0.020 ms |

Bajo ASan/UBSan (-O1) el presupuesto corre en carril report-only con
`GT_ASAN=1` (método de la casa).

## Verificación (puerta 4)

- Oráculo gtest: 240 checks, 0 fallos (`make test`).
- Fuzz gtest: 12000 ops LCG (semilla 0x6770726F) con modelo espejo; invariantes
  por iteración: LIFO exacto, llamadas contadas al End, self ≤ total, Top
  ordenado, Report idempotente. Golden `tests/golden/fuzz_estado_v1.bin`.
- Golden del overlay: `tests/golden/perfil_reporte_v1.txt` (escena fija con
  reloj falso, byte a byte).
- ASan+UBSan limpio en oráculo y fuzz (`make asan`).
- Demo headless: `make demo` (8/8 fases; sin raylib, precedent gmesh/gstream).

## Bugs cazados durante la puerta 4 (con regresión en el oráculo)

1. Modelo espejo del fuzz contaba `llamadas` al Begin; el contrato (y el
   núcleo) cuentan al End — una zona abierta al cerrar frame no cuenta.
2. Presupuesto de Report inicial (0.010 ms) sin holgura entre máquinas:
   0.0086–0.0141 medidos → límite 0.020 con holgura documentada.

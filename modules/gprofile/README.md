# gprofile — profiler de zonas (F2 #7, catálogo §6.10)

Instrumentación de pares `ZoneBegin/ZoneEnd` con **contabilidad EXACTA
por frame**: coste total (con hijos), coste `self` (total − hijos
directos), peor instancia y llamadas por zona; **top-10** determinista y
**dump de texto** parseable. Reloj **INYECTADO** en nanosegundos
(handmade H2): mismo reloj y misma secuencia de llamadas → mismo dump
byte a byte. C99, cero malloc tras Init, compile-out `-DGPR_DISABLED`.

## Por qué existe

F2 del testamento: "poder medir y depurar el motor en vivo". gprofile es
el **modelo de datos del perfil** separado del dibujo: la misma
instrumentación alimenta el top-10 de la consola, el overlay del
consumidor y el golden determinista de la CI (techo: golden de perfil).

## Ejemplo que compila

```c
#include "gprofile.h"
#include <stdio.h>

static uint64_t reloj(void) { return 0; } /* inyecta el tuyo (ns) */

int main(void)
{
    GPR_Init();
    GPR_SetClock(reloj);

    int sim = GPR_Zone("sim");
    int fis = GPR_Zone("fisica");

    for (int frame = 0; frame < 60; frame++) {
        GPR_BeginFrame();
        GPR_ZoneBegin(sim);
        GPR_ZoneBegin(fis);
        /* ... trabajo ... */
        GPR_ZoneEnd();
        GPR_ZoneEnd();
    }
    GPRZoneStats top[10];
    int n = GPR_Top(top, 10);
    for (int i = 0; i < n; i++)
        printf("self=%llu ns total=%llu ns x%u\n",
               (unsigned long long)top[i].selfNs,
               (unsigned long long)top[i].totalNs, top[i].calls);
    GPR_Shutdown();
    return 0;
}
```

Compilación (desde `modules/gprofile`):

```sh
cc -std=c99 -Isrc ejemplo.c src/gprofile_core.c -lm -o ejemplo
```

## API (contrato completo en `docs/DISENO.md`, header `src/gprofile.h`)

| Función | Éxito | Fracaso documentado |
|---|---|---|
| `GPR_Zone(name)` | id estable 0..63 | -1 (tabla llena / nombre NULL) |
| `GPR_ZoneBegin(id)` | apila | pila llena o id malo: descartado y contado |
| `GPR_ZoneEnd()` | desapila y acumula | huérfano: `badCalls` (o empareja un begin descartado) |
| `GPR_Top(out,n)` | cuántas escribió | selfNs DESC, desempate id ASC |
| `GPR_Dump(buf,cap)` | chars escritos | truncado limpio, nunca desborda |
| `GPR_Session(id,...)` | totales de sesión | -1 si id malo |

**Emparejamiento Begin/End en todos los bordes**: un begin que no apila
queda pendiente y lo absorbe el siguiente End extra; las zonas sin
cerrar al `GPR_BeginFrame` se cierran de urgencia con coste hasta el
borde (contadas en `unclosed`, coste a los totales de sesión). La pila
jamás se desincroniza.

## Presupuesto medido (puerta 5)

| Medición | Número | Límite duro (oráculo) |
|---|---|---|
| Par `ZoneBegin+ZoneEnd` (zona hot, gcc -O2, método de la casa) | **~0.000060 ms (54-60 ns)** | 0.0002 ms |
| `GPR_Top(10)` sobre 64 zonas | **≤ 0.0005 ms** | 0.002 ms |

Fecha de medición: **2026-12-19** (sandbox, gcc -O2; el profiler se mide
a sí mismo con reloj real inyectado — la demo F9 reporta 53.6-59.6 ns/par).
Números en `../../test/gprofile/ultima_corrida.log`. Superar el límite = bug de
rendimiento con test de regresión.

## Verificación (puerta 4) y demo (puerta 7)

- **Oráculo gtest 44 checks**: jerarquía exacta con reloj guionado
  (A[B]: total 300/self 200), 3 niveles con paso fijo, BeginFrame reset
  + cierre de urgencia, pila llena (64), End huérfano, begin descartado
  emparejado, Top DESC + empate id ASC, dump golden, presupuestos.
- **Fuzz gtest 20k**: modelo espejo (máquina de pila 1:1) + H2 ×2 por
  iteración (misma secuencia → mismo hash de dump) + golden de estado.
- **Compile-out** verificado (8 checks sobre los no-ops).
- **Demo headless** (`make demo`): 9 fases; H2 del dump; perfil real de
  2000 frames de juego con top-5 impreso; el profiler se mide a sí mismo.
- **Demo visual autónoma** (`make shot`): rasterizador software propio
  (sin raylib/X11/zlib, PNG stored) que dibuja el perfil REAL del
  núcleo: timeline de 64 frames con barras apiladas por zona (un color
  por zona, altura = selfNs) + top-5 horizontal en orden selfNs DESC.
  H2 ×2 byte a byte. Evidencia: `../../examples/gprofile/captura_final.png` +
  `../../test/gprofile/pixel_oracle.py` (34 checks: alturas exactas por zona en 4
  frames muestreados, 64/64 columnas, barras derecha en orden y largo
  exacto) + `../../test/gprofile/ultima_corrida.log`. 100% reproducible aquí.

```sh
make test        # oráculo 44 + fuzz 20k + goldens + presupuestos
make compileout  # no-ops con -DGPR_DISABLED
make demo        # 9 fases headless + top-5 real
make shot        # captura + oráculo de píxeles
make asan        # oráculo + fuzz bajo ASan+UBSan
```

## Decisiones de diseño y límites

- **Reloj inyectado, jamás de muro**: el determinismo de la casa hace
  posible el golden de perfil (techo F2); el reloj real entra solo como
  función inyectada en ../../examples/gprofile/producción.
- **Acumulativos de sesión FUERA del golden** (lección OMEGA): el dump
  golden cubre el frame; `GPR_Session` se verifica con checks aparte.
- **64 zonas / 64 profundidad**, tabla fija: superar = descarte contado
  (`discardedBegins`), jamás crecimiento dinámico.
- **self exacto por nivel**: la pila guarda el acumulado de hijos por
  nivel; self = delta − hijos directos (verificado con escenarios
  anidados de números exactos).
- **No dibuja overlay ni mide GPU** (NO-objetivo); no muestrea; export a
  telemetry = unidad futura (el dump ya es parseable línea a línea).

## Créditos

Conceptos (no código): bgfx (stats de frame por view, orden
determinista), Filament (presupuesto como contrato verificable),
handmade-hero (reloj inyectado, replay determinista). Detalle y
descartes en `docs/REFERENCIAS.md`.

## Benchmark de frames

```c
GPR_BenchmarkReset();
GPR_BenchmarkSample(frameNs);
const GPRFrameStats *fs = GPR_BenchmarkStats();
```

Avg, p99 y worst con array ordenado fijo de 1024 muestras y descarte
contado al superarla. El caller inyecta `frameNs`; no hay reloj interno.
`make test` incluye los checks exactos y `make asan` los repite.

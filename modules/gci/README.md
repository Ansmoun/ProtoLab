# gci — F0 #3: verificador global (`make verify`)

Un comando que corre la verificación de TODOS los módulos de ProtoLab
en orden declarado y deja un reporte unificado determinista. La puerta
de calidad de la casa: si `make verify` no está verde, main no está
sana. Referencias y diseño: `docs/REFERENCIAS.md`, `docs/DISENO.md`.

## Uso (desde la raíz del repo)

```sh
make verify            # todos los módulos: make test + reporte
make verify-asan       # además make asan donde exista
make verify-solo m=gmem  # un módulo (uso del auditor)
```

Salida (formato fijo, sin reloj — byte a byte entre corridas limpias):

```
GCI VERIFY — ProtoLab (F0)
modulo         test  asan
gmath          OK    -
...
TOTAL          38/38 verdes
```

Un módulo entra al catálogo SOLO: que tenga `Makefile` con target
`test:`. Nada que mantener a mano. Los logs completos de cada módulo
quedan en `build/gci/<modulo>.log` para el auditor.

## Oráculo (puerta 4)

`make -C modules/gci test` — 14 checks exactos: árbol falso con
módulos ok/fail/asan bajo `GCI_RAIZ`, reporte contra golden byte a
byte, exit codes (0 verde / 1 fallo / 2 uso), `--solo`, `--asan`,
orden declarado, y determinismo del repo real (dos corridas,
reportes idénticos). El oráculo es auto-hospedado: `verify` incluye a
gci en su propio catálogo y el test usa `GCI_NO_SELF=1` para no
recursionar. Fuzz: no aplica por diseño (gci no parsea datos; su
superficie es la máquina de estados 2-columna, cubierta exacta —
justificación en `../../test/gci/test_gci.sh`).

## Presupuesto de rendimiento (medido 2026-12-17, sandbox)

- Overhead de orquestación: **49 ms por corrida `--solo`** de las
  cuales ~24 ms son el `make` del módulo → **≤ 25 ms de gci**.
- Verificación completa (38 módulos): **2.1 s** de reloj de pared
  (los tests suman ~1.8 s; overhead de gci ~0.3 s ≈ 8 ms/módulo).
- Límite duro declarado: ≤ 10 ms de overhead por módulo verificado.
- Método: reloj de pared (date +%s%N) alrededor de la corrida, en el
  sandbox; el coste de los tests pertenece a cada módulo.

## Decisiones

1. **Fail-visible, sin abortar** (bgfx E2): un módulo caído no corta
   la corrida; el reporte se completa y el exit code es 1.
2. **Reporte sin reloj ni duraciones**: la única salida variable es el
   resultado, que ES el dato (bgfx B1 stats). Determinismo verificable.
3. **Orden declarado como dato** (bgfx B2): pase F0 por criticidad
   (gmath→gtest→gmotor→gmem→ganchos→gtime→gassets→gpack→gconf→gevent→
   gjob→ginput→telemetry), resto alfabético.
4. **Self-hosting**: `make verify` verifica también a gci.

## Límites (qué NO hace)

- No arregla nada: mide y reporta. No corre demos visuales (la
  evidencia visual es por módulo, con su propio oráculo de píxeles).
- No paraleliza (techo: gjob, preservando reporte determinista).
- No decide madurez: las 8 puertas las firma el registry y los pares.

## CREDITS

Conceptos adoptados de [bgfx](https://github.com/bkaradzic/bgfx)
(BSD-2-Clause): API única sobre N backends, stats de formato fijo,
orden declarado, fail-visible. Solo conceptos de la ficha del cuartel;
cero código.

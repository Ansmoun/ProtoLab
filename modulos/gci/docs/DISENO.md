# gci — DISEÑO (puerta 2, escrito ANTES del código)

Verificador global de ProtoLab: **un comando** (`make verify`) que
corre la verificación de TODOS los módulos en orden declarado y deja
un reporte unificado determinista. Roadmap §6.10 ficha 3, fase F0.

## API pública

### 1. `make verify` (raíz del repo)
Corre `modulos/gci/verify.sh`. Código de salida: 0 = todo verde,
1 = al menos un módulo falló o no verificable.

### 2. `modulos/gci/verify.sh [--asan] [--solo <modulo>]`
- `--asan`: además de `make test`, corre `make asan` en los módulos
  que lo tienen (default: OFF — el pase de ASan global es explícito).
- `--solo <modulo>`: verifica un solo módulo (uso del auditor).

### 3. Reporte `build/gci/reporte.txt` (formato fijo, byte a byte)
```
GCI VERIFY — ProtoLab (F0)
modulo         test  asan
audio          OK    -
camera         OK    -
...
TOTAL          38/38 verdes (asan: 0/38)
```
- `OK` = target en verde; `FALLO` = exit != 0; `-` = target ausente.
- Contador final exacto. PROHIBIDO: timestamps, duraciones, rutas
  absolutas — nada que varíe entre corridas limpias del mismo código.
- Además: `build/gci/<modulo>.log` con la salida completa de cada
  módulo (para el auditor; no es determinista y no se compara).

### 4. Catálogo de orden (dato declarado en el script)
1. Pase F0 por criticidad: gmath, gtest, gmotor, gmem, ganchos, gtime,
   gassets, gpack, gconf, gevent, gjob, ginput, telemetry.
2. Resto: alfabético (determinista, glob de `modulos/*/Makefile` con
   target `test:`).

Un módulo nuevo se incorpora solo: basta que tenga `Makefile` con
target `test:`. Nada que mantener a mano.

## Contratos
- C99 no aplica (es tooling shell+make, transversal, nunca en el
  camino del juego — roadmap §4.1 HERRAMIENTAS).
- Determinismo del REPORTE: misma entrada → mismo reporte byte a byte.
- Fail-visible: un fallo no aborta la corrida; se completa el reporte
  y el exit code lo cuenta (bgfx E2).
- Sin red, sin root, sin escribir fuera de `build/gci/`.

## Estructuras de datos
- Lista de módulos = líneas `(nombre, ruta, tiene_asan)` leídas del
  catálogo + glob. El reporte es una tabla de dos columnas.

## Máquina de estados (por módulo)
`PENDIENTE → (make test) → OK|FALLO → (--asan && tiene asan) → OK|FALLO|-`
Al final: conteo + exit code. Sin reintentos (bgfx E2 / anti-métricas).

## Códigos de salida
- `0`: todos los módulos del catálogo verdes (test y, si --asan, asan).
- `1`: al menos un FALLO.
- `2`: error de uso (flag inválido, módulo --solo inexistente).

## Límites (qué NO hace gci)
- No arregla nada: solo mide y reporta.
- No corre demos visuales ni glshot (eso es evidencia de módulo, con
  su propio oráculo; el pase visual es por módulo).
- No paraleliza (techo: gjob). No genera dashboard (techo: texto).
- No decide qué es MADURO: la calidad por puertas la firma el registry
  y los pares; gci solo hace visible el estado de verificación.

## Techo (roadmap §6.10 #3)
- Paralelización con gjob preservando reporte determinista
  (buffers por módulo, orden de reporte = catálogo).
- Dashboard de texto con históricos (goldens de reporte por tag).

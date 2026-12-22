# ProtoLab — telemetry (módulo 14: Telemetría)

Instrumentación ligera para **ver en tiempo real los datos de cualquier
función** de un proyecto: scopes de tiempo con nombre, contadores, gauges,
**presupuestos con aviso** y **captura determinista** para oráculos. Vive
**FUERA del render**: el núcleo no conoce raylib ni 2D/3D (reciclable tal
cual en cualquier proyecto C); el overlay de raylib es una capa fina opcional.

Fusión de los dos mundos y decisiones: [docs/MOTOR.md](docs/MOTOR.md)

```
src/rlt.h          API pública del nucleo ( unico include que consume un proyecto)
src/rlt_core.c     nucleo: canales, anillos, presupuestos, captura. Sin raylib,
                   sin malloc, reloj INYECTABLE (determinismo para el oraculo)
src/rlt_raylib.h   capa fina: overlay (texto + barras + sparklines), escalones 0-3
../../examples/telemetry/demo.c        "la fabrica": escena falsa con 4 subsistemas, F1-F5 en vivo
../../test/telemetry/test_core.c  oráculo gtest: 35 checks clásicos 1:1 + fuzz 20k + golden de captura + presupuesto duro (reloj inyectado, sin ventana)
../../test/telemetry/oracle.c     guion fijo -> captura byte a byte = ../../test/telemetry/golden/captura_v1.txt
../../test/telemetry/compare.c    comparador de capturas entre corridas (detector de regresiones)
../../test/telemetry/ghost.c      prueba del modo fantasma (-DRLT_DISABLED: el modulo NO existe)
```

## Uso (solo invocando funciones)

```c
#include "rlt.h"

RLT_Init(16.6);              // presupuesto global del frame (ms)
RLT_SetClock(mi_reloj, NULL);// opcional; defecto: monotonic del sistema

// ... en tu bucle, alrededor de CUALQUIER funcion:
RLT_FrameBegin();
    RLT_SCOPE(z, "fisica");      // abre scope "fisica"
        RLT_Begin("colisiones"); // scopes anidables (pila fija, 16 niveles)
        RLT_End();
    RLT_ENDZ(z);
    RLT_Count("draws", 42);      // contador del frame
    RLT_Gauge("memoria_kb", 8123.0);
RLT_FrameEnd();

RLT_Budget("fisica", 3.0);   // presupuesto por canal -> aviso over al pasarlo

// lectura: RLT_N()/RLT_Get()/RLT_Find()/RLT_FrameMs()/RLT_FrameOverBudget()
// oraculo: RLT_CaptureStart(f, 1) escribe una fila por frame;
//          RLT_FrameChecksum() = FNV-1a de la fila (diff sin archivos)
```

Con `-DRLT_DISABLED` el módulo **no existe**: mismas llamadas, coste cero
(leccion Tracy: el toggle va a nivel de build).

## Overlay de raylib (capa fina, opcional)

```c
#include "rlt_raylib.h"

RLTO_SetQuality(3);   // 0 off | 1 linea de frame | 2 +canales/presupuesto | 3 +sparklines
RLTO_SetPos(10, 10);
RLTO_SetScale(1.0f);  // escala de ms -> px de las barras

BeginDrawing();
    ...tu escena...
    RLTO_Draw();      // lee del nucleo; F1 conmuta el escalon en vivo
EndDrawing();
```

## Build

```bash
make test                  # oraculo gtest (rlt 38 + rld 1067 + rld_layer 23) + fuzz 20k + goldens + modo fantasma + comparador (headless)
make demo                  # requiere raylib (entorno del laboratorio, como rlight)
make golden-update         # regenerar el golden SOLO ante cambio intencional
```

Estado: [ESTADO.md](ESTADO.md) · API: [docs/API.md](docs/API.md) ·
Método: [docs/MOTOR.md](docs/MOTOR.md) ·
Fases hasta v1.0: [docs/ROADMAP.md](docs/ROADMAP.md)

Dependencias: ninguna (núcleo C99 puro). Sin dependencias de otros módulos
de ProtoLab; rlight ya usa un tablón propio (../../examples/telemetry/telemetry.h) que este
módulo sustituye cuando sus demos migren.

## Demo visual (madurez autónoma)

"La fábrica": escena falsa con subsistemas (input/ia/fisica/render) cuyo
coste real pasa por scopes de telemetría, con el overlay REAL de
`rlt_raylib.h` encendido (escalón 2): cabecera, línea de frame con
presupuesto, canales ordenados por coste con barras y avisos de over en
rojo, contadores y gauges.

```sh
make glshot   # 240 frames, deja ../../examples/telemetry/captura_final.png y pasa
              # ../../test/telemetry/pixel_oracle.py (oráculo de píxeles, stdlib)
```

El oráculo falla si hay pantalla negra, si falta la cinta de cajas o si el
overlay no está (panel, barras, over en rojo). Fix de evidencia: la demo
apagaba el overlay en modo `--shot` y tomaba la captura dentro del bucle
(antes del swap): ambos corregidos.

## Presupuesto de rendimiento

Núcleo sin malloc, sin raylib, reloj INYECTABLE (el oráculo es
determinista byte a byte contra `../../test/telemetry/golden/captura_v1.txt`). Modo
fantasma `-DRLT_DISABLED`: 0 canales, 0 checksum, 0 coste (verificado).
Bajo ASan/UBSan (-O1 instrumentado) los presupuestos se certifican a -O2
nativo (precedente gconf/gphys).

## Madurez autónoma

Paquete de evidencia: `../../examples/telemetry/captura_final.png` (corrida real raylib 6 con
`make glshot`), `../../test/telemetry/pixel_oracle.py` (falla si pantalla negra o falta
la fábrica / el overlay), `../../test/telemetry/ultima_corrida.log` (35/35 + golden 8/8 +
comparador 0 regresiones + rld 1065/1065 + rld_layer 23/23, con fecha).

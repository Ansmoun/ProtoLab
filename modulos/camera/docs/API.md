# API — Camara (modulo 3)

Nucleo puro (`rlc.h` / `rlc_core.c`): C99, sin raylib, sin malloc, determinista.
Capa fina (`rlc_raylib.h`): aplica la transformada final a Camera2D/Camera3D.

## Ciclo de vida (init / tick por frame / shutdown)

```c
RLC_Init();                 // estado a cero, sin tomas, trauma 0
// ... definir tomas, recibir input, etc.
RLC_Tick(dt);               // UNA vez por frame: decide la transformada final
RLC_Get2D(&x, &y, &zoom, &rot);   // o RLC_Apply2D(&cam) en la capa raylib
// ...
RLC_Shutdown();             // libera logica (todo estatico; reinicia a Init)
```

## Tomas

```c
int wide = RLC_AddShot2D("wide", x, y, zoom, rotDeg);      // devuelve id >= 0
int a3   = RLC_AddShot3D("hero", pos3, target3, fov);      // 3D con fov
RLC_MoveShot(id, x, y, z);          // mueve (2D ignora z; 3D usa xyz)
RLC_SetHandheld(id, amp, freq);     // ruido: amplitud px y frecuencia Hz
RLC_Handheld(id, on);               // enciende/apaga (amp 1.0 por defecto)
```

- Maximo `RLC_MAX_SHOTS` (16) tomas; `AddShot` devuelve **-1** si esta lleno.
- Los ids son validos hasta `RLC_Init/Shutdown`.

## Corte y fundido

```c
RLC_Go(id, 0);        // CORTE seco (Resident Evil): activa al instante
RLC_Go(id, 1.0f);     // BLEND de 1 s con curva smoothstep (Cinemachine)
```

- El **primer `Go` tras `Init` es siempre corte** (no hay toma previa de la
  que fundir). Un `Go` a la toma ya activa no hace nada.
- La curva de fundido es smoothstep (misma de la epoca en las
  interpolaciones de sprites): t²(3−2t), exacta en 0, 0.5 y 1.

## Shake por trauma y handheld

```c
RLC_Trauma(0.8f);                    // suma trauma (se satura en 1.0)
RLC_SetShake(decayPorSeg, maxOffPx, maxRotDeg);  // parametrizacion global
float t = RLC_TraumaLevel();         // trauma actual 0..1
```

- El shake es proporcional a **trauma²** (Cinemachine): golpes suaves casi no
  se ven, los fuertes pegan. Decae LINEAL a la tasa declarada hasta 0.
- Offset maximo real = `maxOffPx * trauma²`; sin residuo al llegar a 0.
- El handheld de la toma activa se suma aparte (ruido determinista de 3
  senos encadenados: barato como las tablas de la epoca, sin RNG).

## Lectura de la transformada final

```c
RLC_Get2D(float *x, float *y, float *zoom, float *rotDeg);   // NULL = ignorar
RLC_Get3D(float pos[3], float target[3], float *fov);
int RLC_ActiveShot(void);            // id activo o -1
```

En la capa raylib: `RLC_Apply2D(&Camera2D)` y `RLC_Apply3D(&Camera3D)`
copian la transformada al frame (2D usa target/zoom/rotation; 3D usa
position/target/fovy; fov 0 en tomas 2D deja el Camera3D como este).

## Compile-out

`-DRLC_DISABLED` quita todo el modulo del binario (probarlo: `make ghost`).

## Errores comunes (aprendidos aqui)

1. **Esperar que el primer blend funda desde "nada"**: sin toma previa es
   corte; haz un `RLC_Go(alguna, 0)` inicial si quieres un plano de arranque.
2. **Confundir el destino del blend**: `RLC_Go(id, s)` va HACIA `id` desde
   la activa; el punto medio a mitad de tiempo es el promedio exacto.
3. **Llamar `RLC_Tick` sin dt** (0.0f) es legal pero no avanza blend ni
   decae trauma — sirve para leer la transformada sin mutar.
4. `RLC_MoveShot` con id invalido es no-op seguro (protegido en tests).

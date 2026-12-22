# hooks — módulo 20: Puntos de Enganche 2D/3D (BRAVO)

Anclas con nombre (sockets/hardpoints) sobre hospedadores: se acopla
cualquier cosa (ruedas, alerones, ropa, cámaras, partículas, luces) y la
sigue sin costura. Transformada local + composición mundial en UNA pasada
por frame, orden de declaración = orden de resolución (padres primero).
Núcleo único vec3/quat con dos salidas: 3D (transformada completa) y 2D
(x, y, rotación Z, escala plana). C99 puro, matemáticas propias mínimas,
cero malloc tras `GH_Init`.

## API pública (v0.1.0)

```c
GH_Init(&cfg); GH_Shutdown();

/* la tabla viaja con el modelo: datos, no código */
GHDef coche[] = {
    {"chasis",  -1, {0,0,0}, {0,0,0,1}, {1,1,1}},   /* raíz = hospedador */
    {"eje_del",  0, {1.2,0,-0.8}, {0,0,0,1}, {1,1,1}},
    {"rueda_fl", 1, {0,0,-0.4}, {0,0,0,1}, {1,1,1}},
};
GH_DefineAll(coche, 4);

/* cada frame: el motor alimenta las raíces y resuelve UNA pasada */
GH_SetHostTransform(0, &world_del_chasis);
GH_Resolve(dt);
const GHTransform* w = GH_GetWorld(GH_Id("rueda_fl"));  /* O(1) */

/* acoplar algo con SU local encima: rígido o con retardo */
GHAttachDef banderin = {"banderin", GH_Id("maletero"),
                        {0,0,0.5}, {0,0,0,1}, {1,1,1},
                        GH_SMOOTH, 8.0f, GH_SCALE_INHERIT};
int b = GH_Attach(&banderin);
const GHTransform* wb = GH_GetAttachWorld(b);
GH_Detach(b);                       /* lápida: ids estables, slot reutilizado */

/* salida 2D del mismo núcleo */
GH_Get2D(id, &x, &y, &rotZ, &escalaXY);
```

## Parametrización

- Presupuestos en Init: `maxAnchors` (0=128), `maxAttachments` (0=128);
  desborde = `GH_ERR_FULL`, nunca crece.
- Modo de acoplamiento por pieza: `GH_RIGID` (rueda, alerón) o `GH_SMOOTH`
  con tasa de damp por segundo (prendas ligeras; el retraso estacionario
  es v/tasa — física real es módulo 8).
- Escala del padre por pieza: `GH_SCALE_INHERIT` o `GH_SCALE_COMPENSATE`
  (anti-skew, la lección de Unreal hecha opción).

## Contrato del motor

Las raíces (hospedadores) se alimentan CADA frame con
`GH_SetHostTransform` antes de `GH_Resolve`; sin llamada vuelven a
identidad. Los padres se declaran ANTES que los hijos (si no,
`GH_ERR_ARG`): el orden de declaración ES la pasada topológica, gratis.

## Verificación

- Oráculo: `make test` — oráculo + fuzz en un comando, ambos sobre gtest
  (framework de verificación de la casa). Oráculo: 371 checks (los 353 del
  oráculo clásico migrados 1:1 + sección de determinismo): jerarquía 2
  niveles, tabla de datos, contrato de hospedadores, slots múltiples,
  rígido exacto, smooth con convergencia y dt=0 congelado, compensación
  de escala, lápidas, presupuestos FULL, salida 2D, cadena de 128 niveles
  y golden byte a byte del estado final de una escena determinista
  (`../../test/hooks/golden/determinism_v1.bin`, componentes binarias, dt 1/64 y
  1/128). Fuzz: 50k operaciones LCG con golden propia. Un fallo jamás
  aborta; `GT_ExitCode` decide. ASAN+UBSAN limpio.
- Demo: `make demo` — 7/7 fases (coche declarado en datos, jerarquía viva,
  slots, banderín con damp siguiendo al coche, anti-skew, HUD 2D, coste).
- Coste medido: `GH_Resolve` con 128 anclas en cadena + 128 acoplamientos
  = 0.0069-0.0072 ms (2026-12-18, GT_Budget con límite duro ≤ 0.05 ms;
  0.0172 bajo ASan).

## Dependencias

- NINGUNA. El núcleo y el oráculo son C99 puro sin librerías. Animaciones
  (2) y Físicas (8) aún no existen: los hospedadores se alimentan a mano
  (la demo lo demuestra); cuando existan, se llaman por API pública.

## Documentación

- `docs/ENGINE.md` — dos mundos: sockets de Unreal/attach de Unity ×
  hardpoints a mano de los juegos de coches de la era y slots por bitmask
  de los RPGs; fusion, descartes y coste declarado.
- `STATUS.md` — unidades cerradas con evidencia y siguiente paso.

## Verificación opcional contra raylib real

El núcleo es headless; contra raylib de verdad (setup rlsw del cuartel,
requiere ventana: Xvfb :99), opcional:

```
make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
```

Prueba: la salida 2D (`GH_Get2D`) pintada en una ventana real cae a píxel
exacto donde toca — hospedador + ancla hija con offset, y el offset
ROTADO 90° cuando el hospedador gira (`GH_QuatFromZRot` verificado en el
frame, no solo en números).

## API pública completa

El flujo principal (Init → Define/DefineAll → SetHostTransform → Attach →
Resolve → GetWorld/GetAttachWorld/Get2D) está en "En 10 líneas". Resto de
la superficie (referencia canónica: `src/hooks.h`):

| Símbolo | Papel |
| --- | --- |
| `GH_Parent` | id del padre del ancla (-1 si raíz/hospedador) |
| `GH_Count` | número de anclas declaradas |
| `GH_SetLocal` | ajuste en caliente de la transformada local de un ancla |
| `GH_AttachmentsOf` | lista los ids de acoplamiento montados en un ancla (slots) |
| `GH_QuatFromAxisAngle` / `GH_QuatMul` / `GH_QuatRotate` | matemática de quaternions pública del núcleo 3D |
| `GH_QuatFromZRot` / `GH_QuatToZRot` | puente 2D: rotación Z ↔ quat |
| `GH_GetError` | último error (para ids -1 de Define/Attach) |

## Garantías (verificadas por el oráculo)

UNA pasada por frame O(n+m): anclas en orden de declaración (padres
primero) y acoplamientos después; cero malloc tras Init. Rígido exacto o
smooth con damp exponencial parametrizable; slots múltiples por ancla;
compensación de escala del padre parametrizable (anti-skew). El mismo
núcleo vec3/quat alimenta la salida 2D (proyección plana, rotación Z) y la
3D. Consultas O(1) del resultado cacheado. Coste: 128 anclas en cadena +
128 acoplamientos = 0.0049 ms (contrato <= 0.05). ASAN+UBSAN limpio (U58).

## Límites honestos (v0.1)

Solo jerarquía de transformadas: sin física de eslabones (una cadena que
cuelga es gphys 8 + hooks). Smooth de primer orden (damp exponencial; sin
muelles subamortiguados). Los padres se declaran ANTES que los hijos: por
construcción no hay ciclos, pero mover un hospedador no reordena la
declaración. Quaternions asume unitarios (las matemáticas públicas no
normalizan). Detalles: docs/ENGINE.md.
- Receta de composición con gphys (8): `make fisica` / `make fisica-asan`
  (OPCIONAL, fuera del oráculo headless) — carro y cadena de gphys
  alimentan hospedadores; rígido exacto, smooth con retraso que se disipa,
  y un gemelo gphys sin hooks queda idéntico bit a bit (no intrusión).

## Presupuesto de rendimiento (medido, verificado por el oráculo)

Resolve de 128 anclas en cadena + 128 acoplamientos = 0.005 ms (contrato
≤ 0.05 ms), cero malloc tras Init, ASAN+UBSAN limpio. La demo visual
pinta rects/círculos en las transformadas del núcleo: trivial para
cualquier GPU, objetivo interno >=60 fps equivalentes sobrado.

## Madurez autónoma: captura + oráculo de píxeles

El paquete de evidencia del registry se reproduce exacto con:

```bash
make test                   # oráculo gtest + fuzz 50k: 371 + 3 checks
make asan                   # ambos bajo ASan+UBSan
make fisica                 # composición × gphys: 26 checks (solo APIs públicas)
make glshot                 # RAYLIB_HOME=/workspace/raylib-src-6
# (equivalente: LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu \
#  DISPLAY=:99 ./build/demo_visual --shot ../../examples/hooks/capture_final.png --frames 240)
python3 ../../test/hooks/pixel_oracle.py ../../examples/hooks/capture_final.png   # PIXEL_ORACLE_OK
make rlcheck                # quats verificados a píxel (quirks autodetectados)
```

La captura commiteada es `../../examples/hooks/capture_final.png` (800x480, 240 frames):
coche hospedador en una senoidal, dos ruedas RÍGIDAS en sus anclas,
cañón con offset ROTADO por el quaternion del hospedador y banderín
SMOOTH colgando con damp (lag visible). El oráculo
(`../../test/hooks/pixel_oracle.py`, solo stdlib) falla si la imagen es negra, sin
contenido, o si no ve chasis, cañón, banderín, ancla ni HUD. Corrida
completa en `../../test/hooks/last_run.log`.

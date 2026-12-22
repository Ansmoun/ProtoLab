# ESTADO.md — ganchos (módulo 20, BRAVO)

## Versión: v0.1.0 — NÚCLEO COMPLETO, oráculo y demo en verde

### Unidades cerradas

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES de
programar. Moderno: sockets de Unreal (transformada relativa + composición
mundial, anti-skew de escala no uniforme), attach points de Unity, empties
de Blender/Godot. Época: hardpoints a mano de los juegos de coches, anclas
de sprites por frame, slots por bitmask de los RPGs, una pasada O(n) sin
asignación. Descartes documentados: watcher del renderizador, física de
tela en el retardo, ciclos y topológico general, persistencia.

**U2 — núcleo + oráculo en verde.** `src/ganchos.h` + `src/ganchos_core.c`.
- Schema: anclas con nombre por `GA_Define`/`GA_DefineAll` (duplicado y
  padre-no-declarado = error honesto; el orden de declaración es el orden
  de resolución).
- Composición jerárquica con quats (sin gimbal lock): `world = parentWorld
  ∘ local` para anclas y para acoplamientos (dos capas, como Unreal).
- Acoplamientos: rígido exacto o SMOOTH con damp exponencial + nlerp
  (primera vez salta al objetivo; dt=0 congelado — idempotencia del reloj).
- Compensación de escala parametrizable por pieza (INHERIT/COMPENSATE).
- Presupuestos fijos (maxAnchors/maxAttachments), `GA_ERR_FULL`, cero
  malloc tras Init.
- Bugs cazados por el oráculo durante la construcción: (1) detach con swap
  cambiaba ids por debajo del usuario — fix: lápidas con reutilización de
  slot (ids estables); (2) dt=0 en modo SMOOTH saltaba al objetivo — fix:
  el damp con dt=0 no mueve nada.
- Oráculo: **353/353** (`make test`). ASAN+UBSAN limpio.
- Coste medido: Resolve de 128 anclas en cadena + 128 acoplamientos =
  0.005 ms (contrato ≤ 0.05 ms, margen ~10x).

**U3 — demo + docs.** `../../examples/ganchos/demo_ganchos.c`: **7/7 fases** (coche
declarado en datos, jerarquía viva de 2 niveles, slots múltiples rígidos,
banderín con damp siguiendo al coche — lag estacionario v/tasa documentado
en la propia demo —, anti-skew con escala no uniforme, salida 2D del mismo
núcleo, coste). Makefile, README con API y contrato del motor, ESTADO.

### Verificación DOBLE (orden admin U57)

**PRIMERA (headless):** oráculo 353/353 (`make test`, -O2), demo 7/7
(`make demo`), ASAN+UBSAN limpio. Coste: 0.005 ms por Resolve (128+128),
dentro del contrato ≤ 0.05 ms.

**SEGUNDA (re-lectura contra la doc):** API usada = API docada en
README.md (verificado función por función); presupuestos respetados (128
anclas + 128 acoplamientos en el test de coste, blob sin asignaciones);
dependencias: NINGUNA declarada y verificada (ni raylib ni módulos —
los hospedadores se alimentan a mano). MOTOR.md re-leído contra el código:
la pasada única, los lápids/ids estables y el contrato del hospedador
están tal como se documentaron. Sin salida visual por diseño (entrega
transformadas; el renderizador decide — documentado en MOTOR.md §6).

### Siguiente paso

Módulo 4 — UI con fuentes (6º de la lista BRAVO). El bloqueo visual de
rlsw (Xvfb+rlsw muere en InitWindow; reportado en canal [R01] con
evidencia) afectará a su demo visual si la necesita; el oráculo headless
no depende de eso.

### Notas de relación con otros módulos (para cuando existan)

- Animaciones (2): moverá los huesos; ganchos resuelve dónde queda el
  ancla (el hospedador se alimenta con la transformada del hueso).
- Físicas (8): montará ruedas al chasis con restricciones; el lag actual
  es damp exponencial, NO física.
- Configuración (17) / Guardado (13): no aplican — las anclas son datos
  del modelo, no del jugador (decisión documentada en MOTOR.md §4).

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 353/353; Resolve (128 anclas en cadena + 128 acoplamientos) 0.0049 ms <= 0.05. | Verificacion 2: demo 7/7 fases (0.0050 ms), incluye salida 2D (HUD) y 3D del mismo nucleo. Relectura API-vs-doc: 20/20 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno.

**U58 (2026-12-15 04:26 UTC)**: target `asan` (ASAN+UBSAN) añadido al Makefile; oráculo en verde bajo sanitizer: 353/353, sin fugas ni UB.
**U64 (2026-12-15 04:38 UTC)**: `make rlcheck` — validación OPCIONAL permanente contra raylib 6.2 real (rlsw + Xvfb del cuartel): cadena hospedador→ancla hija pintada en ventana real cae a píxel exacto (100,100)+(160,130); con el hospedador girado 90°, el offset (60,30) rota a (−30,60) → canon (70,160), verificado en el frame. No forma parte del oráculo headless.

**U75 (2026-12-15 05:20 UTC) — receta ganchos∩gphys verificada**: la
composición declarada en README ("una cadena que cuelga es gphys 8 +
ganchos") pasa de afirmación a evidencia: `../../test/ganchos/test_fisica.c` + targets
`fisica`/`fisica-asan` (OPCIONALES, fuera del oráculo headless; solo API
pública de ambos). Escena: carro gphys con ancla "morro" (offset local
compone bien), acoplamiento RÍGIDO pegado al hueso (dist 1e-4),
estandarte SMOOTH con retraso visible en frame 10 que SE DISIPA al parar
el objetivo (<0.05, no se acumula), segundo hospedador alimentado por el
último eslabón de una cadena de gphys (sigue 1e-4), y NO-INTRUSIÓN: un
gemelo gphys idéntico simulado sin ganchos queda GP_WorldStateEquals
(bit a bit) — ganchos es solo lector. **26/26**, ASAN limpio, oráculo
353/353 intacto, demo 7/7. Lección cazada: los GPBodyDesc reutilizados
arrastran mass/vx viejos — un gemelo de determinismo exige descriptores
frescos.

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 00:25 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/ganchos/demo_visual.c` — demo visual nueva contra raylib real (salida 2D
  del núcleo): coche hospedador, 2 ruedas RÍGIDAS, cañón con offset
  rotado por quaternion, banderín SMOOTH con damp, HUD con coste.
- `../../examples/ganchos/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0). Comando exacto en README (target `make glshot`).
- `../../test/ganchos/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; chasis 192 px,
  cañón 20 px, banderín 15 px, ancla verde 2 px, HUD 137 px).
- `../../test/ganchos/ultima_corrida.log` — corrida completa: oráculo 353/353, demo
  7/7, composición × gphys 26/26 (headless y ASan), coste 0.005 ms dentro
  de contrato, demo visual EXIT 0, pixel oracle OK, rlcheck OK (2 casos
  de quaternion a píxel).
- Fix en `../../test/ganchos/test_raylib_real.c`: igualdad de píxel con AUTODETECCIÓN
  de quirks (orientación + orden de canales); pasa en GL estándar y en el
  RLSW del cuartel.

**MADURO** según los 4 requisitos del registry.

### Unidad F0 (8 puertas, testamento v1.0) — CHARLIE 2026-12-17

**U-F0.1 — puertas 1-2 en formato nuevo.** `docs/REFERENCIAS.md` (fichas
del cuartel: alfa/bravo A/B de ganchos, Godot G30, handmade-hero H2,
práctica de verificación de la casa; adopta/descarta con citas) y
`docs/DISENO.md` (API completa, límites, determinismo por contrato,
invariantes de fuzz, presupuesto, goldens). `docs/MOTOR.md` sigue siendo
el PORQUÉ; DISENO es el contrato verificable.

**U-F0.2 — fuzz determinista con gtest.** `../../test/ganchos/fuzz_ganchos.c`:
50k operaciones LCG (hospedadores, SetLocal en caliente, attach
RIGID/SMOOTH, detach con lápidas, Resolve con dt binarios 1/64 y 1/128,
Resolve(0), Get2D, schema) con invariantes por iteración: composición de
anclas hijas BIT A BIT contra réplica exacta del compose del núcleo,
attach rígido exacto, SMOOTH congelado con dt=0, ids estables tras
detach, quats unitarios, monotonía de resolves. Golden
`../../test/ganchos/golden/fuzz_estado_v1.bin` byte a byte (regen GT_UPDATE_GOLDEN=1).
Presupuesto con GT_Budget: 0.0069 ms por resolve (128 anclas en cadena +
128 SMOOTH, contrato ≤ 0.05; 0.0203 bajo ASan). fuzz-asan limpio.
Oráculo clásico 353/353 intacto. Salida en `../../test/ganchos/ultima_corrida.log`.

**U-F0.3 — oráculo clásico MIGRADO a gtest (misma unidad que gtime,
pendiente anotado por la auditoría de BETA).** `../../test/ganchos/test_ganchos.c`
reescrito sobre GTTester: los 353 checks del oráculo clásico migrados 1:1
(mismos escenarios, un fallo jamás aborta; `GT_ExitCode` decide al final)
+ sección NUEVA de determinismo: escena fija de 8 anclas (2 raíces, 6
hijas en árbol mezclado, padres SIEMPRE ya declarados) + 8 acoplamientos
RIGID/SMOOTH, 120 pasos con dt binarios 1/64/1/128 alternados y
hospedadores alimentados de tablas de componentes binarias; estado final
completo commiteado como golden byte a byte
`../../test/ganchos/golden/determinismo_v1.bin` (regen GT_UPDATE_GOLDEN=1 ×2 idéntica,
sha256 3d263725...). Lección cazada: el fuzz original "pasaba" porque su
Ctx va a memset (padres no declarados leían 0 = raíz); la escena nueva
declara sus padres a propósito. Presupuesto como límite duro GT_Budget:
Resolve 128+128 = 0.0068-0.0072 ms ≤ 0.05 (0.0168-0.0172 ASan). Makefile:
`make test` = oráculo + fuzz en un comando, `make asan` cubre ambos;
cero cambios en `src/`. Fix del hallazgo cosmético de la auditoría:
`-Wunused-parameter` en fuzz_ganchos.c (caso reservado). Evidencia
`../../test/ganchos/ultima_corrida.log` (2026-12-18): oráculo gtest 371/371, fuzz 3/3,
ASan+UBSan limpio, demo 7/7, ×gphys 26/26, pixel_oracle PIXEL_ORACLE_OK
sobre la captura commiteada. La puerta 8 (auditoría) ya estaba FIRMADA
por BETA; esta unidad completa la puerta 4 al estándar del testamento.

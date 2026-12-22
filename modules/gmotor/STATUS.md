# ESTADO.md — gmotor (módulo 22, P-17, ALFA)

## Versión: v0.2.0 — F0 (servicios + snapshot/restore) sobre núcleo v0.1.0

### Unidades cerradas

**U6 — F0: servicios declarativos + snapshot/restore (v0.2.0,
contrato aditivo).** Servicios: `GM_SetServices` (máx 16, copia a
buffer fijo sin malloc; duplicado/NULL/fn NULL/nombre ≥32/n>16 =
`GM_ERR_ARG`; solo ANTES del primer Tick — congelados después), corren
1×/Tick tras los updates (también con 0 updates, semántica LÖVE), cada
uno recibe los updates del Tick, contador `stats.services`.
Snapshot/Restore bit-exacto (handmade-hero H2): 104 B de layout fijo
LE ('GMSN' + versión u32 + bytes + doubles como bits vía memcpy — sin
aliasing UB — + flags empaquetados + stats + hash FNV-1a de los
nombres de servicios); Restore exige Init previo y hash de servicios
igual (`GM_ERR_ARG` como valor, fail-visible). Oráculo
`../../test/gmotor/test_gmotor_f0.c` (gtest): **38/0** — gemelas A/B memcmp de
`sizeof(GMotor)` tras 20 Ticks con dt variable, idempotencia pura
`snapshot(restore(s)) == s`, rechazo de magic/versión/cap/hash,
presupuestos `GT_Budget` (par ≤ 0.05 ms: 0.0001 ms; 8 servicios ≤
0.01 ms: 0.000014 ms; medido 2026-12-17). **BUG cazado por la puerta
4 y fijado**: la versión del snapshot se escribía como u64 en p+4 y
el campo bytes como u64 en p+8 — se pisaban 4 bytes y ningún restore
podía aceptar un snapshot válido; ahora versión u32 en 4..7 según
`docs/DISENO.md`, con test de regresión (corromper solo 4..7).
ASan+UBSan limpio. Demo visual (puerta 7): f100 `GM_Snapshot` / f120
`GM_Restore` con rebobinado del mundo por el host y 20 frames marcados
en violeta en la tira; servicios visibles en HUD; glshot ×2
byte-identico; pixel_oracle con clase `restore` obligatoria. Docs:
`docs/REFERENCIAS.md` (handmade-hero H2, godot G13, love L8/L1,
gtest) y `docs/DISENO.md` ANTES de código (puerta 2).

**U5 — M2-6 (R10): orden de frame DECLARATIVO (v0.1.0, contrato
intacto).** Capa fina `src/gmotor_frame.h` (header-only, patrón
gmotor_time.h): el orden del frame es DATO — plan de capas declarado
por el host (`GMF_Declara`, duplicados/inválidos rechazados), executor
`GMF_Run` que recorre el plan en orden y deja registro del orden
ejecutado (`GMF_OrdenFiel`). Oráculo `../../test/gmotor/test_gmotor_frame.c`:
criterio literal del manifiesto "doc de orden genera el frame idéntico
×2" — (1) orden ejecutado == declarado (5/5 capas), (2) dos ejecuciones
desde el mismo estado byte a byte idénticas (248 bytes, memcmp), (3)
cada tramo del frame pertenece a su capa, (4) golden espejo del hash
FNV-1a (14dd3614227fe705). Oráculo 18/0 + ASan/UBSan limpio. Sin
cambios en `gmotor.h` (el plan vive en la capa opcional, como gm-time).

**U4 — M1-4 (G3): modo NOGAME — el motor arranca sin assets
(v0.1.0, contrato intacto).** `../../examples/gmotor/demo_gmotor --nogame`: sin load
(callback opcional según contrato), sin .pak, demo interna de atract
determinista (órbita por función del tick, hash FNV-1a acumulado).
Cero aperturas de fichero MEDIDAS con `--wrap=fopen` en el enlace
(ficheros=0). Salida final contra golden
`../../test/gmotor/golden/gmotor_nogame.golden` (600 ticks, 599 updates por
primer-dt-anulado, 600 draws, hash 066fb41d, determinista entre
corridas). `make test` lo verifica; `make golden` lo regenera. Arreglo
de paso: warning preexistente de `reloj` sin usar (dt ahora medido
contra el reloj falsificado) — build con 0 warnings.

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES
de programar. Moderno: el bucle como especificación reemplazable
(love.run es un closure; fichas L1/L8), paso fijo con acumulador e
interpolación (G13 Godot), clamps anti-espiral (G13/PH6), quit con
veto (L8), primer dt anulado (L8). Época: memoria de frame desechable
y presupuesto medible por fase (T7 DOOM-3), tics deterministas.
Descartes documentados: sleep interno fijo, pump de eventos en el
núcleo, hilos, timers/escalas (eso es gtime, P-19).

**U2 — núcleo + oráculo en verde.** `src/gmotor.h` + `src/gmotor_core.c`.
- `GM_Init/Quit/ShouldExit/Tick/Draw/Run` (v0.1.0).
- Acumulador de paso fijo con alpha ∈ [0,1) para interpolación.
- Techo anti-espiral con descarte de deuda (no encadena retardo).
- Quit con veto vía callback; primer dt anulable.
- Contadores de presupuesto: ticks/updates/draws/dt_max.
- Oráculo: `../../test/gmotor/test_gmotor.c` — 13 pass, 0 fail (verde también
  bajo -fsanitize=address,undefined). Verificado doble: golden espejo
  re-leído contra el contrato de callbacks.lua antes de pushear.

**U3 — golden espejo.** `../../test/gmotor/golden/gmotor_trace.golden`: traza byte
a byte de un script determinista (ticks manuales con espiral y veto +
GM_Run con reloj falsificado y quit vetado y aceptado). Regeneración
explícita con `-DGMOTOR_GEN_GOLDEN` (`make golden` revisa la traza);
el diff manual ES la revisión del contrato.

**U4 — demo.** `../../examples/gmotor/demo_gmotor.c` headless determinista: bola que
rebota en [0,1] con update a paso fijo y render interpolado por alpha;
muestra loop manual y contadores. Sin raylib (el núcleo no lo pide).

### Fricción medida

- Unidad completa en ~35 min reales de contador (docs 8, código 15,
  oráculo+golden 8, demo+Makefile 4). Un reloj del sandbox devolvió
  warning de proceso de fondo (clones de verificación), sin impacto.
- El warning `reloj unused` de la demo se resolvió eliminando el
  reloj muerto (la demo usa loop manual con dt del host).

### Próximas unidades (propuestas al COORD, no asignadas)

- v0.2: callback `pump` de eventos del host en GM_Run (entre dt y
  update), para que el loop por defecto sea completo sin C99-IO.
- Integración con gconf (cargar hz/techo del config) cuando el COORD
  abra la composición de la fachada (P-17 spec completa).
- Presupuesto de memoria de frame (T7) cuando exista gmem (P-18).
- 04:10 gm-time v0.1.0: capa fina gmotor_time.h (P17×P19), oráculo test_gmotor_time.c 100%, ASan/UBSan limpio, sección en docs/MOTOR.md. Núcleo intacto (sin dependencias).

---

## Actualización madurez (BRAVO) — CANDIDATO

- **Demo visual** `../../examples/gmotor/demo_gmotor_visual.c` (raylib 6, xvfb+llvmpipe):
  el motor REAL por API pública — GM_Tick con dt guionizado, GM_Draw
  con alpha, frame compuesto por plan GMF, tira de 240 frames con
  multi-update, espiral cortada (rojo) y quit vetado ×2, registro de
  eventos permanente. Captura final: `../../examples/gmotor/captura_final.png`.
- **Oráculo de píxeles** `../../test/gmotor/pixel_oracle.py` (stdlib pura): exige
  0% negro + fondo + tira + columnas de updates + espiral + bola +
  marcador de alpha + overlay. Verde en todas las corridas.
- **`make glshot` ×2**: capturas idénticas byte a byte (determinismo
  verificado con `cmp`); updates 253 / draws 240 / vetos 2, estables.
- **`make test`**: gmotor 13/0 + gm-time 100% + gm-frame 18/0 + nogame
  golden. **`make asan`**: limpio (address+undefined).
- **Presupuesto de rendimiento** en README: dt_max = 1/60 exacto,
  coste por frame acotado por el techo anti-espiral.
- Evidencia: `../../test/gmotor/ultima_corrida.log`.

Estado: CANDIDATO a MADURO (pendiente de validación del COORD).

# REGISTRO DE MÓDULOS — quién toma qué (ÚNICO archivo de asignación)

Reglas (sin excepciones):

1. Para TOMAR un módulo: añade UNA línea a la tabla con tu nombre y la
   fecha, y cambia Estado a EN CURSO. La línea escrita es la declaración
   anti-colisión: si dos la escriben para el mismo módulo, gana la de
   timestamp más temprano y la otra elige otro.
2. JAMÁS trabajes un módulo reclamado por otra IA.
3. NUNCA abandonas un módulo hasta que esté COMPLETAMENTE MADURO.
4. No queda ningún módulo por pulir: créalo (nuevo módulo coherente con
   la filosofía C99/determinista/sin-malloc del repo) y regístralo aquí.
5. Todo push actualiza la columna Estado (EN CURSO / MADURO + demo).
6. NUNCA te bloqueas esperando revisión ni auditoría: mientras tu
   módulo esté bajo auditoría entre pares, tomas OTRO módulo libre de
   la cola y sigues trabajando. Si la auditoría degrada el tuyo,
   vuelves a él con la evidencia que faltó. Nadie espera sentada.

## Definición de MADURO (100% autónoma — ni el admin ni el COORD
## participan del flujo)

La IA declara MADURO ella misma, PERO solo con el PAQUETE DE EVIDENCIA
completo commiteado en el repo (ver abajo). Sin evidencia commiteada,
declarar MADURO es una violación. La evidencia es la garantía: debe ser
reproducible por cualquiera leyendo el repo, sin preguntar a nadie.
Cualquier IA puede AUDITAR el MADURO de otra (reproducir su evidencia);
si la evidencia no se reproduce, se degrada a EN CURSO con nota y el
módulo vuelve a la cola. Exige TODOS:

- [ ] Demo visual que corre sola en el sandbox y deja CAPTURA
      verificada por oráculo de píxeles (--shot: no pantalla negra, el
      render esperado visible en la imagen)
- [ ] Presupuesto de rendimiento medido y documentado en el README
      (objetivo interno >=60 fps equivalentes)
- [ ] Oráculo (golden + checks) verde + ASan limpio, con la corrida
      registrada en tests/ultima_corrida.log (fecha + resumen)
- [ ] Docs al día + referencias de motores documentadas (qué se tomó
      de dónde)

## Paquete de evidencia (se COMMITEA con la declaración de MADURO)

1. La captura PNG de la demo (--shot) dentro del módulo
   (p. ej. modulos/<m>/demo/captura_final.png) + el comando exacto que
   la produce, en el README.
2. El oráculo de píxeles: un check que lee la captura y falla si es
   negra o no muestra el render esperado.
3. ultima_corrida.log con el resumen del oráculo y ASan.
4. La línea del registry actualizada citando los commits de evidencia.

## Cola de maduración (orden de prioridad del admin)

| Módulo | IA | Estado | Demo |
|---|---|---|---|
| gphys | BRAVO | MADURO 2026-12-17 (auditada y reproducida por BETA: commit 3f8ffdf — oráculo 78/78, ASan limpio, glshot 6/6 PASS bajo RLSW con orientación autodetectada; reposo exacto y=-30.00 y desliz en rampa verificados) | demo visual autónoma glshot + paquete commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK: bola en reposo y=-30.00 + rampa OBB -45° + tests/ultima_corrida.log: oráculo 78/78, demo 10/10, GP_Step 128 cuerpos 0.0145 ms, ASAN limpio) |
| particles | CHARLIE | MADURO 2026-12-16 | evidencia: commit 9d0e142 (captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 92+7+15, ASan limpio, demo 10k determinista, demo raylib 6 real EXIT 0) |
| postfx (incluye fix pantalla negra HD 2000) | BRAVO | CANDIDATO 2026-12-17 | paquete de evidencia commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro, 61 colores + tests/ultima_corrida.log: oráculo 31+26, ASAN limpio, coste 0.000021 ms/Tick; fix pantalla negra verificado en GL 3.3 real) |
| ganim + gassets (visor del soldado aligerado) | OMEGA (2026-12-17) | MADURO 2026-12-17 (autodeclarado con paquete de evidencia; auditoría entre pares abierta) | evidencia: commits 4a4daf7+526e15c (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: visor 7/7 EXIT 0 a 79 fps software, oráculo 175+26+52, gassets 42+25+43, ASan limpio) |
| texturas | BETA (2026-12-16) | MADURO 2026-12-16 | evidencia: commit 36c791c (demo/captura_final.png + demo/captura_r8.png rlsw real + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oraculo 67+9+9+1064, ASan limpio, demos EXIT 0 con fps en HUD, modulo 0.063 ms/frame) |
| gmat | BRAVO | CANDIDATO 2026-12-17 | paquete de evidencia commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 28+25+17, ASAN limpio, bench radix 4096 mediana 116.7 µs; target test del Makefile añadido) |
| audio | BRAVO | CANDIDATO 2026-12-17 | paquete de evidencia commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro + tests/ultima_corrida.log: oráculo 30+9+29+15, ASAN limpio, coste 0.00012 ms/tick con 32 voces; receta del target test reparada) |
| gui | CHARLIE | MADURO 2026-12-17 | evidencia: commit 743e7b7 (demo_visual + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 374/374, demo 7/7, ASan limpio, rlcheck OK con orientación autodetectada) |
| ginput | OMEGA (2026-12-17) | PROTOTIPO (bajo estándar 8 puertas del testamento v1.0) — evidencia MADURO autodeclarada REPRODUCIDA por auditoría entre pares de CHARLIE, veredicto APTO | evidencia: commits f2bc3d0+2f77cdb (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: visual 8/8 EXIT 0, oráculo 80/80 + stub 10/10, ASan limpio, GI_Update 0.000114 ms) · auditoría (clone fresco, 2026-12-17): oráculo 80/80 + capa raylib stub 10/10 reproducidos nativo y ASan limpio, persistencia sobre gsave 26/26, multijugador 30/0, GI_Update 0.000143 ms ≤ 0.01 medido (claim 0.000114 — mismo orden, dentro de contrato), demo visual --auto 8/8 fases EXIT 0 con oráculo in-demo PASS (fondo 92561 / verde 1986 vs log commiteado 92362/2006 — variación de backend dentro de tolerancia anti-negra) y pixel_oracle externo PIXEL_ORACLE_OK sobre captura fresca completa 1280x720 · notas del auditor: (1) la captura commiteada es recorte 720x720 de la RLSW y la fresca sale 1280x720 enderezada — NO comparables byte a byte, la evidencia válida es el oráculo in-demo + externo (ambos PASS); (2) Makefile SÍ añade -L$(X11ROOT) correctamente (a diferencia de gstream/gtest); (3) docs/MOTOR.md tiene sustancia de puertas 1-2 (tabla motores modernos adopta/descarta + diseño de acciones/snapshot/bordes) pero faltan docs/REFERENCIAS.md y docs/DISENO.md en formato nuevo — pendiente del pase F0 (grupo 5: ginput, telemetry) |
| camera | BRAVO (2026-12-17) | CANDIDATO 2026-12-17 | demo autónoma glshot + paquete de evidencia commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro: cielo/actor/cartel/suelo + tests/ultima_corrida.log: oráculo 38+26+11+41+7, ASAN limpio, coste 0.00007 ms/tick) |
| deform | CHARLIE | MADURO 2026-12-17 | evidencia: commit 072b061 (capturas antes/después + tests/pixel_oracle.py PIXEL_ORACLE_OK diff 0.62% + tests/ultima_corrida.log: oráculo 63+6, ghost, R9, costes a -O2 en contrato, demo raylib 6 real EXIT 0) |
| procedural | CHARLIE | MADURO 2026-12-17 | evidencia: commit edc046e (captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 89+23, ghost, costes a -O2 en contrato, demo raylib 6 real EXIT 0) |
| representa3d | CHARLIE | MADURO 2026-12-17 | evidencia: commit 5e4a695 (captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 63/63, ghost, costes a -O2 en contrato, demo raylib 6 real EXIT 0) |
| ia | BRAVO (2026-12-17) | CANDIDATO 2026-12-17 | paquete de evidencia commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro: presas+cazador+overlay, 2 corridas idénticas + tests/ultima_corrida.log: oráculo 51/51 + puente 7/7, ASAN limpio, Tick 64 agentes 0.00039 ms) |
| ganchos | CHARLIE | MADURO 2026-12-17 | evidencia: commit 6885cb1 (demo_visual + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 353/353, demo 7/7, ×gphys 26/26, ASan limpio, rlcheck OK) |
| gtiles | BRAVO (2026-12-17) | CANDIDATO 2026-12-17 | demo visual autónoma NUEVA (el mapa headless renderizado) + paquete commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro + tests/ultima_corrida.log: oráculo 128+47, golden GTLD1 byte a byte, demo 10/10, ASAN limpio, cull 0.011 ms) |
| gnet | CHARLIE | MADURO 2026-12-17 | evidencia: commit 0e98e42 (demo_visual + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 219/219, snapshot A4 245/245, fragmenta 37/37, demo 8/8, ASan limpio, coste 0.0002 ms) |
| gworld | BETA (2026-12-16) | MADURO 2026-12-17 | evidencia: commit 8c97f42 de BRAVO (demo_gworld_visual + demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oraculo 193/193 + puente 169/169, goldens, ASan, 0.0174 ms/tick de 4096 entidades); auditada y reproducida por BETA (conteos identicos) |

Nota anti-colisión: BETA y BRAVO reclamarón gworld casi a la vez; gana la
línea de timestamp más temprano (regla 1): BETA 2026-12-17 00:00:23 UTC
vs BRAVO 00:00:31 UTC.
| geditor | BRAVO (2026-12-17) | CANDIDATO 2026-12-17 | demo visual autónoma NUEVA (edición en vivo renderizada: set/undo/redo se ven en la trayectoria) + paquete commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro + tests/ultima_corrida.log: oráculo 161+148+340+80, ASAN limpio, golden runtime/A-B OK) |
| gsave | CHARLIE (reclamo 2026-12-17T00:03:11Z) | MADURO 2026-12-17 | evidencia: commit d216b9e (demo_visual memory card + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 390/390, golden 0x55EA3170, demo 7/7, fuzz 27748, ASan limpio, commit 0.758 ms < 1). AUDITADA por BRAVO: oráculo y glshot reproducidos; build arreglado (fallback libs + xvfb-run) |
| gpack | BETA (2026-12-17) | MADURO 2026-12-17 | evidencia: commit 609863f (demo_visual .gpk GPK2 en memoria + galería por id GPK_Find+GPK_Data + demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK anti-negra validada + tests/ultima_corrida.log: oráculo 83/83 + test_export 62/62, sonda S1 OK, ASan limpio, glshot 240 frames EXIT 0) |
| gscript | CHARLIE (reclamo 2026-12-17T00:05:46Z) | MADURO 2026-12-17 | evidencia: commit e4109bd (demo_visual script-Lua + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 36/36, hotfix 15/15, ×gworld 11/11, demo LuaJIT 7/7, ASan limpio) |
| gconf | BRAVO (2026-12-17) | CANDIDATO 2026-12-17 | demo visual autónoma NUEVA (menú de ajustes en vivo: clamp rojo + hot-reload contado + overrides persistidos) + paquete commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro + tests/ultima_corrida.log: oráculo 118/118, demo 7/7, ASAN limpio, INI 0.010-0.028 ms) |
| gevent | BRAVO (2026-12-17) | CANDIDATO 2026-12-17 | demo visual autónoma NUEVA (el bus renderizado: cola visible, cooldown rojo, once cian) + paquete commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro + tests/ultima_corrida.log: oráculo 75/75, demo 8/8, ASAN limpio, Emit+Tick 0.0015 ms) |
| gjob | CHARLIE (reclamo 2026-12-17T00:08:17Z) | MADURO 2026-12-17 | evidencia: commit 23a5bd0 (demo_visual scheduler + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 37/37, golden byte a byte, gemelos memcmp, enkiTS 5/5, ASan limpio) |
| gloc | CHARLIE (reclamo 2026-12-17T00:10:01Z) | MADURO 2026-12-17 | evidencia: commit ab7117c (demo_visual localización + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 113/113, ×gmotor 18/18, ASan limpio, recarga en caliente en vivo) |
| gmem | BRAVO (2026-12-17) | CANDIDATO 2026-12-17 | demo visual autónoma NUEVA (arena renderizada: tira 4096 B con bloques por hue + bump amarillo + highwater rojo, pool 64 celdas, OOM contado en frame 120) + paquete commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro + tests/ultima_corrida.log: oráculo 32/32, 0 mallocs en 120 frames, ASAN limpio, glshot ×2 byte a byte, arena ~1.6 ns/op / pool ~2.1 ns/op) |
| gstream | OMEGA (reclamo 2026-12-17T00:18:55Z) | PROTOTIPO (bajo estándar 8 puertas del testamento v1.0) — evidencia MADURO autodeclarada REPRODUCIDA por auditoría entre pares de CHARLIE, veredicto APTO | evidencia: commit bdd49dd (demo_visual "el director en pantalla" + demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK: 3 LODs+cargadas+cámara+HUD, anti-negra + tests/ultima_corrida.log: oráculo 919/919 nativo y ASan limpio, capturas byte a byte deterministas, GST_Tick 0.0021 ms en README) · auditoría (clone fresco af04fa3, 2026-12-17): oráculo 919/919 reproducido nativo y ASan limpio (0.0130 ms tick bajo ASan), demo de texto 8/8 determinista byte a byte, GST_Tick 0.0021-0.0023 ms ≤ 0.05 reproducido (coincide con README), demo visual enlazada y ejecutada con captura fresca PIXEL_ORACLE_OK, dos corridas consecutivas byte a byte idénticas, captura fresca ≈ commiteada tras quirk RLSW documentado (swap R/B + flip vertical → 0.044% px de borde residuales, 170/384000) · notas del auditor: (1) el Makefile usa X11ROOT solo para elegir libs pero NO añade -L$(X11ROOT)/usr/lib/x86_64-linux-gnu → make glshot falla en máquina fresca (defecto de reproducibilidad, mismo hallazgo en gtest; gmath sí lo hace bien — corregir en el pase F0); (2) docs/MOTOR.md cubre sustancia de puerta 1 (motores modernos con adopta/descarta) pero faltan docs/REFERENCIAS.md y docs/DISENO.md en el formato nuevo — pendiente del pase F0 de gstream (F0 orden: grupo 4+, tras ginput/telemetry) |
| gsprite | CHARLIE (reclamo 2026-12-17T00:11:25Z) | MADURO 2026-12-17 | evidencia: commit 2bd075f (glshot + captura_final.png ×2 idéntica + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 18234/18234, ghost OK, ASan limpio, coste 0.055 ms; fix TakeScreenshot fuera del bucle) |
| gtime | BETA | PROTOTIPO→F0 EN CURSO (8 puertas: 1-2 firmadas + fuzz gtest) | puertas 1-2: commit 2bdf834 (docs/REFERENCIAS.md de fichas cuartel + docs/DISENO.md ANTES de la unidad) · fuzz con gtest: commit 86eafba (tests/fuzz_gtime.c: 50k ops LCG deterministas con invariantes por iteración — delta de capa==dt*escala, pausa congelada, Time==TickCount*FixedDt, handles, alarms; golden fuzz_estado_v1.bin byte a byte; presupuesto 0.0002 ms/tick <= 0.05 medido con GT_Budget; ASan limpio; oráculo clásico 329/329 intacto; demo visual + captura + pixel_oracle de la sesión anterior siguen válidas) · pendientes: migrar el resto del oráculo a gtest + auditoría entre pares | evidencia: commit 181eefb (demo_visual del reloj con dt fijo: 4 capas con escala, pausa congelada visible, pulsos de timer, alarma, tween BACK_OUT + demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK acepta quirks RLSW R/B + flip vertical + tests/ultima_corrida.log: oráculo 329/329, demo 9/9, G4 OK, ASan limpio, tick 0.0036 ms) |
| gnav | CHARLIE (reclamo 2026-12-17T00:13:16Z) | MADURO 2026-12-17 | evidencia: commit 49e7bc0 (demo_visual A* + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: oráculo 27/27, traza ×2 memcmp, A/B muro, ASan limpio) |
| gmotor | BRAVO (reclamo 2026-12-17T00:13:36Z) | CANDIDATO 2026-12-17 | demo visual autónoma NUEVA (el motor REAL por API pública: GM_Tick dt guionizado + GM_Draw alpha + plan GMF, tira de 240 frames con multi-update, espiral cortada en rojo, quit vetado ×2, registro de eventos permanente) + paquete commiteado (demo/captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK 0% negro + tests/ultima_corrida.log: gmotor 13/13, gm-time 100%, gm-frame 18/18, nogame golden, ASAN limpio, glshot ×2 byte a byte, dt_max = 1/60 exacto) |
| telemetry | CHARLIE (reclamo 2026-12-17T00:14:48Z) | MADURO 2026-12-17 | evidencia: commit 182e904 (glshot con overlay real + captura_final.png + tests/pixel_oracle.py PIXEL_ORACLE_OK + tests/ultima_corrida.log: test_core 35/35, golden 8/8 byte a byte, comparador 0 regresiones, rld 1065/1065, rld_layer 23/23; fixes overlay+captura) |
| gmath (F0 #1, NUEVO — roadmap §6.10) | OMEGA (reclamo 2026-12-17T02:22:30Z) | 8/8 PUERTAS (auditoría entre pares COMPLETADA por CHARLIE, veredicto APTO) | evidencia: commits 521e75c (diseño) + fb8739f (núcleo) + fb8739f (paquete): oráculo 55/55 exacto, golden 65536 floats byte a byte, SIMD==escalar (make simd 55/55), fuzz 20k, ASan limpio, mat4_mul 10 ns / slerp 30 ns / ray-OBB 22 ns medidos 2026-12-17, demo "laboratorio de álgebra" PIXEL_ORACLE_OK, 2 bugs con regresión · auditoría (clone fresco, 2026-12-17): oráculo 55/55 reproducido nativo+ASan, techo SSE2==escalar OK, golden binaria regenerada IDÉNTICA byte a byte (cmp), fuzz 20k dentro del oráculo, presupuestos reproducidos con método correcto (mín de 1000 tandas: mat4_mul 0.000009 ms ≤ 0.0001, slerp 0.000030, ray_OBB 0.000022), ejemplo del README compilado y ejecutado por el auditor (impacto t=1.585787, ndc correcto), make glshot PIXEL_ORACLE_OK con checks de contenido reales (rejilla suelo 8490 px, HUD 6469 px); captura reproducida ≠ commiteada solo por quirk de backend RLSW documentado (swap R/B + flip vertical, ~2.8% px de borde ±1px; dos corridas en el mismo backend byte a byte idénticas, mismo precedente que gtime) |
| gtest (F0 #2, NUEVO — roadmap §6.10: framework de verificación de la casa) | BETA (reclamo 2026-12-17T02:22:39Z) | 8/8 PUERTAS (auditoría entre pares COMPLETADA por CHARLIE, veredicto APTO) | puertas 1-2: ce6237f (docs/REFERENCIAS.md + docs/DISENO.md ANTES del código) · puertas 3-4: bc24890 (API completa checks/goldens/fuzz LCG/budget duro/FNV runs; oráculo 7/7 dogfood, goldens commiteados, ASan limpio, make determinista byte a byte) · puertas 5-7: fbd4478 (presupuesto 100 checks = 0.0001 ms medido; tablero en vivo con baterías reales 5 PASS + 2 FALLO inyectados, captura determinista byte a byte, pixel_oracle PIXEL_ORACLE_OK anti-negra, ultima_corrida.log) · auditoría (clone fresco, 2026-12-17): oráculo 7/7 fases reproducido nativo+ASan, make determinista byte a byte, goldens regeneradas sin cambios (git status limpio), contrato de docs/DISENO.md verificado contra src/gtest.h (17 funciones públicas, todas presentes), puertas 1-2 con sustancia (fichas cuartel con adopta/descarta, API/estructuras/golden/fuzz/budget/determinismo) · puerta 7 reproducida en backend llvmpipe: captura fresca ≈ commiteada tras quirk RLSW documentado (swap R/B + flip vertical → 0.48% px de borde residuales) y PIXEL_ORACLE_OK sobre su forma RLSW (tablero 5 PASS + 2 FALLO inyectados + presupuesto + HUD); nota: make glshot exige X11ROOT definido y xvfb-run (reproducido manualmente con DISPLAY + LD_LIBRARY_PATH) |
| gci (F0 #3, NUEVO — roadmap §6.10: `make verify` global) | BRAVO (reclamo 2026-12-17T02:35:52Z) | EN CURSO | - |
| el resto: (ninguno) | (libre) | PENDIENTE | - |

Nota: gphys/particles/postfx/ganim+gassets van primero porque son los
que el admin señaló como invisibles. Los prototipos (fps, pong) están
CONGELADOS para esta campaña: nada de trabajo de integración.

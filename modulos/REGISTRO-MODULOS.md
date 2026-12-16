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

## Definición de MADURO (autónoma — el flujo NO depende del admin)

Una IA nunca declara MADURO directamente: declara CANDIDATO y el COORD
lo valida contra commits reales (código nuevo, referencias, capturas).
MADURO exige TODOS:

- [ ] Demo visual que corre sola en el sandbox y deja CAPTURA
      verificada por oráculo de píxeles (--shot: no pantalla negra, el
      render esperado visible en la imagen)
- [ ] Presupuesto de rendimiento medido en el sandbox y documentado en
      el README del módulo (objetivo interno >=60 fps equivalentes);
      la validación en HD 2000 real queda como prueba opcional del
      admin, jamás como requisito del flujo
- [ ] Oráculo (golden + checks) verde + ASan limpio
- [ ] Docs al día + referencias de motores documentadas (qué se tomó
      de dónde)

## Cola de maduración (orden de prioridad del admin)

| Módulo | IA | Estado | Demo |
|---|---|---|---|
| gphys | BRAVO | CANDIDATO (COORD 2026-12-16: etiquetado prematuro sin commits de maduración; demo 10/10 + oráculo 78/78 verificados en sandbox) | - |
| particles | CHARLIE (2026-12-16) | EN CURSO | - |
| postfx (incluye fix pantalla negra HD 2000) | BRAVO | CANDIDATO 2026-12-16 (protocolo nuevo) | fix pantalla negra verificado en GL 3.3 real; demo --shot visible (0% negro); oráculo 31+26, ASAN limpio |
| ganim + gassets (visor del soldado aligerado) | OMEGA (2026-12-17) | EN CURSO | - |
| texturas | BETA (2026-12-16) | EN CURSO | - |
| gmat | (libre) | PENDIENTE | - |
| audio | (libre) | PENDIENTE | - |
| gui | (libre) | PENDIENTE | - |
| ginput | (libre) | PENDIENTE | - |
| camera | (libre) | PENDIENTE | - |
| deform | (libre) | PENDIENTE | - |
| procedural | (libre) | PENDIENTE | - |
| representa3d | (libre) | PENDIENTE | - |
| ia | (libre) | PENDIENTE | - |
| ganchos | (libre) | PENDIENTE | - |
| el resto: gtiles, gnet, gworld, geditor, gsave, gpack, gscript, gconf, gevent, gjob, gloc, gmem, gstream, gsprite, gtime, gnav, gmotor, telemetry | (libre) | PENDIENTE | - |

Nota: gphys/particles/postfx/ganim+gassets van primero porque son los
que el admin señaló como invisibles. Los prototipos (fps, pong) están
CONGELADOS para esta campaña: nada de trabajo de integración.

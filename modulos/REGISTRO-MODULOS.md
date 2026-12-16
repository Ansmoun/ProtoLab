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

## Definición de MADURO (los 4 requisitos, todos)

- [ ] Demo visual que el admin compila y corre en su máquina
      (RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src)
- [ ] Performance verificada en Intel HD 2000 / GL 3.3 (>=60 fps en la demo)
- [ ] Oráculo (golden + checks) verde
- [ ] Docs del módulo al día (README/estado)

## Cola de maduración (orden de prioridad del admin)

| Módulo | IA | Estado | Demo |
|---|---|---|---|
| gphys | BRAVO | MADURO 2026-02-19 | demo 10/10 + oráculo 78/78 + rlcheck 2/2 |
| particles | CHARLIE (2026-12-16) | EN CURSO | - |
| postfx (incluye fix pantalla negra HD 2000) | BRAVO (2026-12-16) | EN CURSO | - |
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

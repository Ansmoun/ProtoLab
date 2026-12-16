# ESTADO — ProtoLab/gloc (módulo 23, P-20 Localización)

## v0.1.0 — B4 (BACKLOG): tablas por idioma + recarga en caliente (2026-12-16)

**Qué**: localización en C99 puro — internado de claves con ids estables
(FNV-1a + tabla abierta, cero colisiones visibles), idiomas con parser
key=value (comentarios #/;, espacios recortados, \n escapado, duplicado gana
el último), cadena de consulta activo → fallback → clave misma, recarga en
caliente in situ (ids intactos, contador `reloads` para el editor), unload
con invalidación de activo/fallback, stats (misses, ignoredLines). Arena única
de 256 KB preasignada: cero malloc por consulta y por recarga.

**Bugs cazados por el oráculo (corregidos en tests, no en núcleo)**:
1. El oráculo asumía que una recarga UNÍA tablas: la semántica correcta es
   REEMPLAZO completo (una clave no re-declarada cae al fallback) — fijado y
   documentado en docs/MOTOR.md §3.
2. `strcmp(x, NULL)` en dos checks (SEGV real del oráculo, no del módulo):
   sustituidos por checks de NULL directos.
3. entries vs retorno de carga: el retorno cuenta pares parseados (dup suma),
   entries cuenta claves distintas — ambos semánticas válidas, ambas
   documentadas.

**Evidencia**:
- Oráculo **73/73** checks, limpio bajo ASAN+UBSAN (incluye líneas de 3 KB,
  9 claves sobre límite de 8, NULLs sistemáticos, unload con consumidores).
- Demo **7/7**: cambio de idioma en vivo en el frame exacto, fallback en
  cadena, recarga con id estable y texto nuevo, clave visible como última
  reserva, 100k consultas = 1.0 ms, recarga completa = 0.04 ms.
- Determinismo: dos mundos con la misma secuencia → misma foto (memcmp).

**Fuente de diseño**: contrato RPG Maker ($data releído, expectativa U67 de
MODULOS-PENDIENTES), cadena de fallback gettext, ids internados estilo asset
DB moderno. Sin código de terceros.

**Pendiente**: pluralización (cuando gui/dialogo la pida), carga de buffers
desde archivo por parte del host/hotloader.

- v0.3.0 — B32 (BRAVO, jornada 1): formato por id internado.
  - `GLC_FormatById(w, id, out, cap, args, nargs)`: igual que GLC_Format
    pero resolviendo el texto por id (GLC_Intern) — salta la búsqueda de
    clave en hot loops. Mismas reglas ({{ }}, tokens intactos, truncado
    con NUL, fallback). Sobrevive a recargas en caliente (el texto nuevo
    se formatea). -1 si id inexistente o args malos.
  - Refactor: el cuerpo común vive en format_text (una sola
    implementación para clave e id; el oráculo 99 anterior sigue verde
    sin cambios).
  - Oráculo 113/113 (antes 99): equivalencia con GLC_Format, recarga en
    caliente, id inexistente, defensiva NULL. ASAN+UBSAN limpio, demo 8/8.

- v0.2.0 — B20 (BRAVO, jornada 1): formato con argumentos posicionales.
  - `GLC_Format(w, key, out, cap, args, nargs)`: sustitución {0..9} en un
    pase determinista, buffer DEL HOST (sin malloc, sin estado); token sin
    argumento se deja INTACTO; escapes {{ }}; truncado con techo cap y
    NUL garantizado; respeta idioma activo + fallback.
  - Oráculo 99/99 (antes 73), ASAN+UBSAN limpio, demo fase 8.
  - Lección: la recarga en caliente de un idioma borra TODAS sus claves
    (values fuera, ids intactos) — un test que recarga con un set parcial
    pierde las claves anteriores (fallback se come la diferencia).
- S6 (M2-4, BRAVO, jornada 3): gloc × gmotor — cambio de idioma EN VIVO.
  - `demo/demo_gloc_gmotor.c`: composición SOLO por APIs públicas; bucle
    gmotor determinista (dt 1/60 del host, 120 frames), HUD por frame con
    GLC_FormatById; frame 60 SetLanguage dentro del update (el f060 ya
    renderiza inglés), frame 90 recarga de la tabla "en" (el f090 ya
    sirve texto editado por el MISMO id).
  - Demo-oráculo 18/18 (spanish→inglés→editado, stats 120/119/120 por el
    primer dt anulado, ids estables, tabla íntegra tras recarga, gemelos
    memcmp), ASAN+UBSAN limpio; Makefile con target demo_gloc_gmotor+asan.
  - Hallazgo: el primer dt anulado de gmotor resta un update → el último
    frame renderizado es f119; un check que apuntaba a f120 leía un hueco
    vacío (bug del guion, no del módulo ni del motor).

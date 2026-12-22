# ESTADO — ProtoLab/gsave (módulo 13, Guardado de datos)

## v0.2.0 — Fase 2 del roadmap: compresión opcional (2026-12-15)

**Qué**: `GSV_COMPRESS_RLE` — RLE adaptativo POR ENTRADA (la era comprimía
así sus saves): solo se guarda comprimido si gana bytes; en memoria la
entrada siempre vive cruda (transparente al consumidor). Formato de
contenedor v2 (`comp u8` + `storedLen u32` por entrada); los archivos v1 se
siguen leyendo (migración de FORMATO, probada con un archivo v1 construido a
mano en el oráculo).

**Evidencia**:
- Oráculo **94/94** checks (10 nuevos: RLE gana en tilemap — 2085 -> 101
  bytes, 4.8% —; roundtrip transparente; dataset aleatorio se queda crudo y
  no rompe; archivo v1 legado se carga).
- Golden regenerado A PROPÓSITO (cambio de formato declarado):
  `0xEA9F7002 -> 0x55EA3170`. Demo 7/7 intacta (usa NONE por defecto).
- Coste del encode: O(bytes), un malloc temporal por entrada durante el
  commit, liberado al terminar.


## v0.1.0 — primera unidad verde (2026-12-15)

**Qué es**: contenedor de guardado con garantías — atómico (tmp + renombre),
íntegro (CRC32 de archivo completo + validación estricta de límites),
versionado (magic `GSV1` + versión de formato + cadena de migraciones
declarativa vN→vN+1), con espejo `.bak` estilo memory card PSX y budgets de
época (pool de entradas + arena bump, parametrizables). Un contenedor, dos
usos: KV tipado (config/global) y bloques binarios opacos con versión.

**Los dos mundos**: investigación y fusión documentadas ANTES de programar
en `docs/MOTOR.md` (Unity/Godot/Unreal/Bevy × PSX/SNES/N64/Doom). Decisiones
de adopción y descarte con porqués, incluida la lección de las bases del
ecosistema (open-aurum, ShakoTan, Lane).

**Evidencia**:
- Oráculo: **83/83 checks** (`make test`), sin warnings (`-Wall -Wextra`,
  gcc 14.2). Cubre: vector conocido de CRC32, roundtrip KV completo,
  persistencia entre sesiones, primera partida, corrupción de byte medio
  (rechazo), truncado (rechazo), espejo (recuperación por principal podrido
  Y por principal ausente — ventana entre renombres, reparación del
  principal, principal+espejo muertos = error limpio), migraciones (bloque
  viejo sin migradores queda en v1; cadena v1→v2→v3 aplicada al cargar y
  persistida; re-carga sin migraciones pendientes), presupuestos (pool,
  arena, nombre inválido/largo = error explícito), autosave (respeta
  presupuesto, escribe al vencerlo, coste cero con flag limpio).
- Golden determinista: **CRC32 del archivo canónico = 0xEA9F7002**, fijado
  con `make golden-update` (primera fijación del formato v1). El formato es
  byte-exacto: mismo dataset → mismos bytes.
- Demo: **7/7 fases** (`make demo`, exit 0) — primera partida, commit
  atómico, re-apertura, corte de luz con recuperación del espejo, migración
  v1→v2, autosave por presupuesto, coste medido.
- **Coste medido** (sandbox, commit de 4 KB + KV con espejo): **0.75 ms sin
  fsync** (contrato < 1 ms, CPU del módulo) / **2.2 ms con fsync** (I/O de
  disco, durabilidad máxima). Máquina objetivo del laboratorio (Celeron 847,
  frame 16.6 ms): pendiente de confirmar por el admin, el coste es I/O de un
  tirón, no un bucle por frame.

**Decisiones con evidencia (no intuición)**:
- El espejo por COPIA del archivo (1ª versión) se midió A/B: 1.12 ms/commit;
  sustituido por **doble renombre atómico** (rotación de slots de la era):
  0.75 ms/commit, **-33%**, con salida byte-idéntica (golden intacto, sin
  regenerar). La copia solo queda en el camino de reparación tras una
  recuperación (raro por definición).
- `fsync` es PARÁMETRO (`syncWrites`, defecto ON): medido que domina el
  coste (0.75 → 2.2 ms); es durabilidad contra corte de luz, el proyecto
  decide. Una config a cero NUNCA desactiva la durabilidad silenciosamente.
- Los `Set*` devuelven `GSvResult`: un presupuesto agotado (`GSV_ERR_FULL`)
  nunca falla en silencio.
- Los getters con clave ausente/tipo equivocado devuelven el defecto (camino
  feliz de PlayerPrefs); `HasKey`/`GetKind` desambiguan. Documentado como
  decisión, no como accidente.

**Dependencias de otros módulos**: ninguna (C99 puro, sin raylib). Diseñado
PARA ser consumido: el módulo 17 (Configuración) se apoyará en este
contenedor (schema = bloque versionado; hot-reload = re-Load); el 14
(Telemetría) puede leer `GSv_GetStats()`.

**Siguiente**: unidad 2 candidata — compresión opcional con presupuesto
medido (RLE/lz por bloque), o API multi-instancia si el ecosistema lo pide.
Pendiente del admin: confirmar costes en el Celeron 847.

**Bloqueos**: ninguno.

## Verificación DOBLE (orden admin U57, 2026-12-15)

**PRIMERA (headless):** oráculo re-ejecutado: **94/94** (`make test`); demo
re-ejecutada: **7/7** fases ("LA PARTIDA SOBREVIVE AL APAGÓN").

**SEGUNDA (re-lectura contra la doc):** API del header comparada contra
`docs/API.md` — completa (los lectores/escritores del migrador están
documentados en forma abreviada `GSv_ReadU8/U16/.../Str/Bytes`, verificado
uno a uno); presupuestos y dependencias: sin contradicciones. Sin salida
visual por diseño (módulo headless).

**Bloqueos**: ninguno propio. Nota de entorno U56 para el COORD: el parche
rlsw del setup NO se aplicaba en silencio (`|| true`); aplicado a mano; el
smoke raylib+Xvfb sigue muriendo en InitWindow (SIGSEGV sin shim xkb,
cuelgue con él) — reportado en canal [R01].

**ACTUALIZACIÓN (2026-12-15 04:23 UTC)**: el bloqueo de entorno está
RESUELTO con el setup completo del cuartel (`setup_x11root.sh` +
`setup_raylib6_rlsw.sh`): smoke raylib 6.2 rlsw bajo Xvfb corre limpio
(InitWindow + DrawText + screenshot: fondo (40,40,60) y 940 px de
RAYWHITE verificados en el PNG des-filtrado), SIN LD_PRELOAD en el
proceso cliente (solo LD_LIBRARY_PATH y DISPLAY=:99).

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo headless completo 94/94 checks ok (golden CRC32 = 0x55EA3170, esperado). | Verificacion 2: demo 7/7 fases (commit atomico medio 0.587 ms sin fsync < 1 ms; 2.139 ms con fsync de disco). Relectura API-vs-doc: 39/39 simbolos publicos docados (seccion "API publica completa" anadida al README). Modulo headless C99 puro por diseno: demo sin ventana verificada.

**U58 (2026-12-15 04:26 UTC)**: target `asan` (ASAN+UBSAN) añadido al Makefile; oráculo en verde bajo sanitizer: 94/94, sin fugas ni UB.

**U69 (2026-12-15 04:39 UTC) — Fase 3 del roadmap CERRADA**: iteración de
claves en orden de inserción (`GSv_KeyAt`) + `GSv_Defrag()` (compactación
de la arena a lo vivo EXACTO, O(bytes) en sitio). Oráculo: **390/390**
(antes 112; +278 checks: iteración estable al borrar, defrag = suma exacta
de vivos, 128 KB con mitad muerta), ASAN/UBSAN limpio, golden intacto
(0x55EA3170), demo 7/7. Medición: defrag de 65 KB vivos en ~1.9 µs
(29 ns/KB). Bug cazado de paso: `g_stats.bytes` quedaba obsoleto tras una
sobreescritura con reasignación (corregido: ahora se actualiza en la rama
de reasignación de `set_entry`). API pública: 41 símbolos (39 + 2).

**U78 (2026-12-15 06:55 UTC) — fuzz determinista del núcleo**:
`../../test/gsave/test_fuzz.c` + targets `fuzz`/`fuzz-asan` (OPCIONALES, hormigonadora
fuera del oráculo). LCG con semilla fija (sin rand), 20 000 ops mixtas
sobre 64 claves (set de 5 tipos / delete / verificación), invariantes
contra sombra en cada op, `GSv_Defrag` cada 2 500 ops con iteración
completa verificada, y ciclo commit→apagón→load que reproduce la sombra
EXACTA (mirror). **27 748/27 748** checks, nativo y ASAN limpio; oráculo
390/390 y golden intactos. Cero bugs destapados: el núcleo aguanta el
bombardeo — la madurez medida, no asumida.

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/gsave/demo_visual.c` — demo visual nueva contra raylib real: memory card
  estilo PSX sobre el contenedor REAL (CRC32 + espejo .bak). Juego que
  avanza (xp/nivel/bloque), commit cada 45 ticks; byte 60 del archivo
  EN DISCO corrompido en el tick 150 (corte de luz) y recuperación por
  espejo en el 155: `recoveries=1`, banner RECUPERADO DEL ESPEJO.
- `../../examples/gsave/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0; commits=7 cargas=1 recuperaciones=1). Comando
  exacto en README (target `make glshot`).
- `../../test/gsave/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; filas 4049 px,
  banner 2194 px, acentos verdes 388 px, azul CRC 166 px, iconos 55 px).
- `../../test/gsave/ultima_corrida.log` — corrida completa: oráculo 390/390, golden
  0x55EA3170, demo 7/7, fuzz 27748/27748 (nativo y ASan), ASan+UBSan
  limpio, costes a -O2 en contrato (commit 0.758 ms sin fsync < 1),
  demo visual EXIT 0, pixel oracle OK.

**MADURO** según los 4 requisitos del registry.

## Unidad F0 (CHARLIE, 2026-12-18 01:50 UTC) — oráculo y fuzz bajo gtest

- `../../test/gsave/test_gsave.c`: oráculo clásico MIGRADO 1:1 a gtest (390 checks,
  13 secciones intactas; golden CRC del formato 0x55EA3170 como check
  gtest; CLI --golden/--golden-update conservado). Cero cambios en `src/`.
- `../../test/gsave/fuzz_gsave.c` NUEVO (reemplaza test_fuzz.c): `GT_Fuzz` 100k
  iteraciones (techo F0 módulos críticos), semilla 0x65A17E; ops set(5
  tipos)/delete/verificar contra sombra clave a clave, defrag periódico
  con verificación total; al final commit→apagón→load con sombra EXACTA.
  Golden byte a byte del archivo final `../../test/gsave/golden/fuzz_archivo_v1.bin`
  (magic GSV1; regen ×2 sha256 idéntico ff058e7f…).
- Presupuesto duro `GT_Budget`: Commit fuzz 64 claves (MIRROR, sin fsync)
  ≤ 1.0 ms — mismo contrato "< 1 ms" de la madurez (0.758 ms). El commit
  CON fsync es I/O del anfitrión: reportado, sin contrato.
- Makefile: test = oráculo + fuzz en un comando; asan = ambos
  instrumentados (ASan+UBSan limpio).
- Evidencia: ../../test/gsave/ultima_corrida.log (2026-12-18); demo 7/7 +
  pixel_oracle OK; formato SIN cambios (golden CRC intacto).

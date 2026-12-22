# ESTADO — ProtoLab/gpack (módulo 25, P-11 Empaquetado)

## v0.1.0 — B6 (BACKLOG): formato GPK1 + pack_tool + lector (2026-12-16)

**Qué**: empaquetado del juego en C99 — formato GPK1 (magic/version/count/
dataOffset + tabla ordenada por nombre con nombre plano, size, offset +
blob con archivos alineados a 16), builder in-memory determinista (qsort
por nombre; dos builds con igual contenido = bytes idénticos), lector
zero-copy con búsqueda binaria acotada (nombres sin NUL + NameLen),
presupuesto exacto de tamaño (GPKB_TotalSize), y herramienta pack_tool
(POSIX, recursiva, aplasta rutas sub/x.y -> sub_x.y).

**Bugs cazados por el oráculo (corregidos en el núcleo)**:
1. Padding de tabla calculado desde la cabecera en vez de desde el fin de
   la tabla: el archivo crecía de más y el lector desalineaba.
2. entry_at leía size/offset en offsets fijos, ignorando la longitud del
   nombre (layout real: nameLen, nombre, size, offset).
3. Fotos del oráculo con padding sin inicializar (memcmp no determinista).

**Evidencia**:
- Oráculo **50/50** checks, limpio bajo ASAN+UBSAN (incluye paquete
  truncado a mitad del blob: mount ok y dato fuera del buffer => NULL sin
  crash, magic/versión malos, nombres de 300 chars, duplicados rechazados).
- Demo **6/6**: export de 3 recursos (4144 bytes, tamaño escrito ==
  presupuestado), carga con contenido íntegro, orden binario verificado,
  hot-swap de parche (config v2), magic corrupto rechazado, 100k ciclos
  mount+find+unmount en 1.9 ms.
- Herramienta probada end-to-end: directorio con subdirectorio -> .gpk ->
  test de carga externo que encuentra sub_b.txt (TEST_DE_CARGA_OK).
- Fusión documentada de Godot G4/G16/G24, Defold D2, LÖVE L11. Sin GPL:
  cero código externo.

**Pendiente**: cifrado por archivo (sobre G46), compresión por archivo
(sobre G47), remap de directorios virtuales, one-file (pegar al binario).

- v0.3.0 — B29 (BRAVO, jornada 1): búsqueda por prefijo.
  - `GPK_FindPrefix(p, prefix, len)`: lower bound binario sobre la tabla
    ordenada — índice de la PRIMERA entrada cuyo nombre empieza por el
    prefijo, -1 si no hay. El rango completo se enumera desde ese índice
    mientras el nombre siga empezando por el prefijo. Prefijo vacío =
    entrada 0. Nota de orden: bytes crudos ('.' 0x2E < '_' 0x5F), o sea
    assets.png va ANTES que assets_img_a.png.
  - Oráculo 83/83 (antes 71): rango de prefijo (3 y 4 entradas), vacío,
    sin match, exacto, defensiva NULL. ASAN+UBSAN limpio, demo 6/6.

- B30 (BRAVO, jornada 1): pack_tool up2 (migración).
  - `pack_tool up2 <p.gpk> <salida.gpk>`: lee un GPK1 (sin checksums) y lo
    reescribe como GPK2 recalculando FNV-1a por entrada. Rechaza paquetes
    ya GPK2+. Probado de punta a punta: GPK1 fabricado con el formato
    exacto (entradas de 10 bytes, alineación 16) -> up2 -> verify íntegro
    -> extract -> cmp byte a byte de las 3 entradas.

- B27 (BRAVO, jornada 1): pack_tool list.
  - `pack_tool list <p.gpk>`: cabecera (versión, nº entradas) + una línea
    por entrada (índice, tamaño, nombre) + total de bytes. rc 1 si el
    paquete no se puede leer/montar.

- B26 (BRAVO, jornada 1): pack_tool extract.
  - `pack_tool extract <paquete.gpk> <dir>`: verifica integridad primero
    (GPK2 corrupto NO se extrae, rc 1) y vuelca cada entrada a
    `<dir>/<nombre>` (nombres planos, como el builder los aplasta).
    mkdir del destino, nombres acotados, rc 1 si alguna entrada falla.
  - Round-trip probado: pack -> verify -> extract -> cmp byte a byte de
    las 3 entradas (texto, binario con NULs, 5000 bytes aleatorios).
    Bug cazado en camino: GPK_Count llamado tras GPK_Unmount (uso tras
    liberar) — corregido guardando el total antes.
  - Oráculo del módulo intacto: 71/71, ASAN+UBSAN limpio.

- v0.2.0 — B22 (BRAVO, jornada 1): integridad por entrada (GPK2).
  - El constructor escribe AHORA GPK2 (misma familia "GPK1", version 2):
    cada entrada añade su FNV-1a de 32 bits (offset 2166136261, primo
    16777619) tras el offset.
  - `GPK_Mount` acepta GPK1 (entrada de 10 bytes, sin checksums) y GPK2
    (14 bytes); versiones desconocidas se rechazan.
  - API nueva: `GPK_Version`, `GPK_Fnv1a` (al host), `GPK_Checksum`
    (almacenado), `GPK_Verify` (recalcula y compara; 0 íntegro, n>0 =
    primera corrupta índice+1; GPK1 = 0 por definición).
  - Oráculo 71/71 (antes 50), ASAN+UBSAN limpio, demo 6/6.
  - Bug del propio desarrollo: Verify trataba entradas VACÍAS (size 0)
    como corruptas; el FNV-1a del vacío es el basis y es válido.
  - Retrocompatibilidad verificada: gassets_gpk 25/25 y puente BRAVO
    169/169 con packs v2 sin cambios de API.

- v0.3.0 — S5 (ALFA, M2-3 BACKLOG): gexport, empaquetado final (j4).
  - `tools/gexport.sh <dir> <salida_base> [binario]`: orquesta el paso
    final del pipeline de assets — pack GPK2 + verify + manifiesto
    determinista + copia del binario al lado del .gpk (como exe+.pck de
    Godot). PACK_TOOL env permite apuntar al binario construido.
  - `pack_tool manifest <p.gpk> <salida.txt>` (nuevo modo): cabecera
    "GPK<ver> <n> entradas <total> bytes de datos" + por entrada
    índice/tamaño/FNV-1a hex/nombre plano. Determinista.
  - Test de carga `../../test/gpack/test_export.c` (end-to-end con system() sobre
    pack_tool + gexport.sh reales): fixture determinista de juego
    (FNV-seeded, sin rand), export ×2 -> paquete y manifiesto idénticos
    byte a byte; montaje GPK_Mount + GPK_Verify==0 + version==2;
    verificación por entrada (Find + size + memcmp + checksum ==
    GPK_Fnv1a del original, con golden exactos); arranque del juego:
    config por nombre (índice 3 en tabla ordenada) + 3 assets por
    prefijo GPK_FindPrefix.
  - Oráculo: 62/62 + 83/83; ASan+UBSan limpio ×2; 0 warnings
    (-Wall -Wextra); golden: paquete 4944 bytes, datos 4741, FNV por
    entrada (2f1165dd/1f3d461c/ff7f0b1e/af9927d5/235e2437).

## Sonda S1 (ALFA, j4, M2-5 BACKLOG): pak + lectura por id + corrupción detectable

`../../test/gpack/s1_sonda.c` (make s1): criterio S1 del MANIFIESTO-PARIDAD — build
empaqueta 3 assets (GPK2), runtime lee POR ID (GPK_Find binaria,
inexistente = -1), y un paquete corrupto es DETECTABLE: 1 byte volteado
en el blob → GPK_Verify señala la entrada corrupta (1) mientras la
entrada sana sigue leyéndose byte a byte. Determinista ×2 (diff vacío),
ASan+UBSan limpio, oráculo 83/83 + 62/62 intacto.

- v0.4.0 — BETA (j5): MADURO — paquete de evidencia visual completo.
  - `../../examples/gpack/demo_visual.c` (make visual → build/demo_visual): UN .gpk GPK2
    construido en memoria (fmemopen; 8 entradas: 6 texturas RGBA 96×96
    procedurales + 2 etiquetas), GPK_Mount + GPK_Verify integro, galería
    pintada POR ID del paquete (GPK_Find + GPK_Data zero-copy) como
    mosaicos 12×12 de DrawRectangle (rlsw no rasteriza quads con textura
    RGBA), HUD con GPK_Count/bytes presupuestados/verify; --shot para
    captura headless y --frames para bucle acotado.
  - Makefile: target `glshot` (RAYLIB_HOME + libs X11 según X11ROOT,
    mismo patrón que gworld/texturas) — compila, corre 240 frames y pasa
    el oráculo de píxeles.
  - `../../test/gpack/pixel_oracle.py` (solo stdlib: zlib+struct): decodifica el PNG
    y exige no-pantalla-negra, fondo dominante (ambas orientaciones del
    quirk BGR de RLSW), las 6 zonas de mosaico ≥15 colores c/u (116
    colores totales en la captura) y HUD de stats. Captura negra
    sintética: 7 fallos (anti-negra validado).
  - Corrida: 240 frames headless (xvfb + RLSW GL 1.6 software), EXIT 0,
    49.5 fps medios, verify=0, 229648 bytes presupuestados; captura
    `../../examples/gpack/captura_final.png` (960×540); log `../../test/gpack/ultima_corrida.log`.
  - Núcleo intacto: oráculo 83/83 + test_export 62/62, ASan+UBSan limpio,
    sonda S1 OK, demo headless 6/6.

- v0.4.0 — Unidad F0 (BETA, 2026-12-18): puertas 1-2 + verificación gtest
  + hallazgo O(n²) arreglado.
  - Puertas 1-2 ANTES de la unidad (commit 338714b): docs/REFERENCIAS.md
    (fichas cuartel G16/G24/G36 + D2 + L11/L2 + H1/H2 + S5, adopta/
    descarta con citas; descartes: cifrado, compresión, remap, mounts
    múltiples, dedup content-addressed — con porqué) y docs/DISENO.md
    (formato GPK1/GPK2, API contrato completa, límites, errores como
    valores, determinismo, presupuesto, qué NO hace).
  - ../../test/gpack/test_gpack.c migrado a gtest: 89 checks (los ~82 clásicos +
    golden del paquete en disco + NULLs). Fallos contabilizados, jamás
    exit(); GT_ExitCode decide. ../../test/gpack/fuzz_gpack.c NUEVO: fuzz gtest
    12k ops LCG (adds válidos/inválidos/duplicados, nombres f000..f079),
    verificación íntegra rebuild+mount+verify cada 8 ops con invariantes
    (tabla estrictamente creciente, Find por NOMBRE exacto, checksum
    almacenado == FNV recalculado, FindPrefix rango correcto, TotalSize
    == escrito, contadores) + golden de estado + presupuestos duros.
  - HALLAZGO (puerta 5 cazando puerta 3): entry_at caminaba la tabla por
    consulta → Verify O(n²) = 1.14 ms con 512 entradas. FIX en el
    núcleo: el mount precalcula el índice de offsets de entrada (un
    calloc más en el mount, cero malloc por consulta); consultas O(1).
    1.14 → 0.027 ms (42x). Formato sin cambios: goldens y export ×2
    byte a byte idénticos.
  - Evidencia (../../test/gpack/ultima_corrida.log, 2026-12-18): oráculo gtest
    89/89, carga gexport 62/62, fuzz 12k 4/4, ASan+UBSan limpio, demo
    6/6, s1 OK, pixel_oracle PIXEL_ORACLE_OK sobre captura commiteada,
    presupuestos: caliente 0.0015-0.0017 ms ≤ 0.05 · carga 0.0255-0.030
    ms ≤ 0.20 (nativo; 0.0039/0.075-0.094 bajo ASan).
  - Makefile: test = oráculo + carga + fuzz; asan cubre los tres; fuzz
    target nuevo. Pendiente: puerta 8 (auditoría entre pares).

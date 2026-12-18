# ESTADO — ProtoLab/gassets (módulo 28)

- v0.1.0 — UNIDAD 1 verde (BRAVO, B14/P-02, jornada 1).
  - Contrato ANTES que código: docs/MOTOR.md (WAD/PK3/GRP por nombre
    ficha X20 × UIDs/manifiestos/hot-reload de Godot-Unity-Unreal ficha
    G2; fusión: ids estables + versiones + dependencias explícitas con
    suciedad transitiva + consumo en orden determinista; descartes:
    I/O, GPK, mtime → v0.2 como HOST de este estado).
  - `src/gassets.h` + `src/gassets_core.c`: ids internados estables,
    versiones por publish, arena de bytes 256 KB, aristas idempotentes
    con anti-ciclo, propagación sucia transitiva, drain en orden de id.
  - Oráculo 42/42 (ASAN+UBSAN limpio), golden byte a byte (captura_v1),
    demo headless 4 fases, coste medido 0.004 ms por ciclo de 1000
    assets en cadena (contrato ≤ 0.05).
  - Bugs cazados por el propio oráculo antes del commit: (1) stats
    .assets nunca se actualizaba en GA_Id (check "stats assets" lo
    exigió); (2) test con literal más corto que el size declarado →
    ASAN global-buffer-overflow REAL cazado en un test de límites (y
    repetido en la demo): regla de la casa — el size que se pasa a
    publish debe medirse, no estimarse; (3) expectativa del callback:
    el dependiente sucio reporta SU versión (0), no la de la causa.
- v0.2.0 — UNIDAD 2 verde (BRAVO, B17, jornada 1): HOST GPK (puente fino
  con gpack 25, composición SOLO por APIs públicas).
  - `src/gassets_gpk.{h,c}`: fuentes GPK1 montadas (último montado gana,
    semántica de parche estilo rodir de Xash3D), importación explícita
    (GA_GPK_Import → GA_Publish: versión++, suciedad transitiva),
    GA_GPK_WhereIs y GA_GPK_ResetSources.
  - Oráculo puente 25/25 (parche pisa base, hot-unmount del mod,
    drain con versiones propias, gemelos memcmp), ASAN limpio,
    demo puente 4 fases con golden propio (captura_gpk_v1).
  - Bugs cazados: (1) la lista de fuentes del puente era estática sin
    reset — el mundo B heredaba fuentes del A → GA_GPK_ResetSources;
    (2) el bucle gemelo heredaba la sesión de la sección anterior (el
    patrón Shutdown-antes-de-gemelos volvió a morder, tercera vez).
- v0.3.0 — UNIDAD 3 verde (BRAVO, M2-1/S2, jornada 3): HOST de ficheros
  por mtime — hot-reload EN VIVO (la textura editada se recarga en vivo).
  - `src/gassets_host.{h,c}`: vigilados por path (nombre de asset = path,
    id estable), Tick por frame: stat → si el mtime cambió, leer →
    publicar SOLO si el contenido difiere (touch sin cambios = cero churn);
    primera observación publica v1; lectura fallida NO avanza el mtime
    visto (reintento al siguiente tick); borrado cuenta error sin corromper
    estado. Reloj y lectura INYECTABLES (SetStatFn/SetReadFn): el oráculo
    corre con disco en memoria, cero reloj del sistema.
  - Oráculo hot-reload 43/43 (carga inicial, tick sin cambios, edición en
    vivo con suciedad transitiva, touch sin churn, dos ediciones en el
    mismo tick en orden de id, borrado+recreación, fallo de lectura+
    reintento, techo de vigilados, gemelos memcmp), ASAN+UBSAN limpio,
    demo S2 7 fases con ficheros REALES y reloj inyectado, golden propio
    (captura_hot_v1). Suite íntegra: 42+25+43 = 110 checks, 3 goldens.
  - Bugs cazados por el propio oráculo antes del commit: (1) el guion
    tocaba el mtime del .mat y el host (correctamente) recargaba también
    SU fichero — el test, no el módulo, era el bug; (2) la carga inicial
    sin drenar dejaba dirtyNow≠0 y tumbaba las expectativas siguientes
    (cuarta mordida del patrón Shutdown/drain-antes-de-comparar).
- Pendiente (v0.4): aviso de recarga por gevent, caché de import.
- v0.3.1 (OMEGA, 2026-12-17): stat POSIX del host con mtime en
  NANOSEGUNDOS (st_mtim, _POSIX_C_SOURCE 200809L) — dos escrituras en el
  mismo segundo ya se detectan (requisito del visor del soldado, que
  regenera el fixture en vivo; el chequeo de ganim/gassets
  test_ganim_solidado lo ejercita). Suites intactas: 42+25+43, goldens
  byte a byte, ASAN+UBSAN limpio. El host es consumido por el visor
  (modulos/ganim/demo/demo_ganim_solidado.c): camino
  disco→GA_HOST→publish v1→v2→DrainReloads→GAN_LoadGLB en verde.
- v0.4.0 (OMEGA, 2026-12-18): F0 — handles con refs, bundles GAB1 y
  carga asíncrona (misma unidad que ganim F0; la puerta 4 perdida en el
  apagón se reconstruye aquí).
  - `src/gassets.h` + `src/gassets_core.c`: GA_Acquire/Release/
    HandleBytes/Refs (handle = id 20b | versión 24b | gen 20b, 0 jamás
    válido), GA_GetErrorCode, GA_BundleSerialize/BundleLoad (formato
    "GAB1" ver 1, orden canónico id ASC con dedupe, carga atómica en 2
    pasadas con política tolerante a causa ausente), GA_Request/Pending/
    Fulfill/Cancel (cola FIFO sin hilos, determinista). GAStats extended
    (handlesLive, pendingNow, acquires, releases, requests, fulfills).
  - Oráculo F0 (gtest) 114 checks, 0 fallos + goldens gab1_bundle_v1 y
    gab1_fuzz_final_v1 + fuzz 20k con modelo espejo de refs/pending/
    version verificado bit a bit. Suite íntegra 42+25+43+114.
    ASan+UBSan limpio en 4 binarios. Demo f0demo 7/7 DEMO_OK.
  - Presupuestos 2026-12-18 (GT_Budget, -O2, 2000 muestras): serialize
    64 assets 0.011 ms ≤ 0.05; load 64 assets c/Shutdown+Init 0.045 ms
    ≤ 0.10; Acquire+Release 0.0000038 ms ≤ 0.0001. Bajo sanitizers el
    límite corre ×4 (instrumentación, no núcleo).
  - BUGS cazados por el propio oráculo (puerta 4) antes del commit:
    (1) GA_BundleLoad pasada 1 re-walk de deps con entry_dep REBOBINABA
    r.pos a depPos tras entry_read (que ya consumió deps+payload) → la
    entrada siguiente se leía desalineada y TODO load devolvía ARG con
    el mundo a medio aplicar; fix: el walk redundante fuera.
    (2) El mismo rebobinado en la pasada 2B dejaba el lector dentro de
    la entrada y r.ok=false → la pasada 2C leía basura y NO publicaba
    (load=3 pero versión 0 y sin bytes); fix: r.pos restaurado al fin
    de la entrada (payloadPos+size) tras las aristas.
    (3) pack_handle con id 0 + versión 0 + gen 0 daba handle 0, el
    centinela → un acquire del primer asset devolvía "inválido"; fix:
    gen arranca en 1 al registrar (handle 0 jamás válido).
  - Contrato afinado por el oráculo: handle adquirido ANTES del primer
    publish = NULL + GA_OK (aún sin bytes), NO GA_ERR_STALE; STALE solo
    tras publish de otra gen/versión.

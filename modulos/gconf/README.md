# gconf — módulo 17: Motor de Configuración (BRAVO)

Ajustes con **schema validado**: nombre, tipo, default, límites. El schema es
la ley — declarar es crear; sin declaración no hay lectura ni escritura.
Tres capas de autoridad: `default del schema ← override del usuario/sesión`,
con lectura O(1) por id. C99 puro, sin malloc tras `GC_Init`, sin ventanas.

## API pública (v0.1.0)

```c
GC_Init(&cfg); GC_Shutdown();                 /* ciclo de vida */
GC_Define("video.ancho", GC_INT, 1280, NULL, 320, 3840);  /* schema */
int id = GC_Id("video.ancho");                /* -1 si no declarado */
GC_SetInt(id, 1920);                          /* valida: clamp o strict */
int64_t v = GC_GetInt(id, 0);                 /* O(1), valor vigente */
GC_IsOverridden(id); GC_Reset(id); GC_ResetAll();
int w = GC_OnChange("audio.volumen", fn, ud); /* hot-reload explícito */
GC_OffChange(w);
GC_ReloadText(ini);  GC_DumpText(buf, cap);   /* INI plano de la era */
GC_LoadOverrides(blob, len); GC_DumpOverrides(buf, cap); /* para gsave */
const GCStats* st = GC_GetStats();
```

Tipos: `GC_INT`, `GC_FLOAT`, `GC_BOOL`, `GC_STR` (hasta 63 chars).
Modo de validación parametrizable: `GC_MODE_CLAMP` (satura, defecto — el
camino de la era) o `GC_MODE_STRICT` (rechaza con `GC_ERR_REJECT`).
Presupuesto parametrizable: `maxEntries` (0 = 64 ajustes).

## Verificación

- Oráculo: `make test` — 118 checks (schema, defaults, frontera clamp/strict,
  duplicados, presupuesto, INI roundtrip con líneas malas contadas, callbacks
  On/Off, reset, overrides binarios con error honesto ante clave no
  declarada, reinicio limpio). ASAN+UBSAN limpio.
- Demo: `make demo` — 7/7 fases, incluida persistencia real con gsave (13):
  los overrides sobreviven a un reinicio del proceso vía bloque versionado
  `GSv_PutBlock("config", ...)`.
- Demo visual autónoma: `make glshot` — el menú de ajustes jugado en vivo
  (SETs que validan, CLAMP en rojo, hot-reload contado, overrides
  persistidos y recargados en cian), 240 frames headless (xvfb+llvmpipe),
  verificada por `tests/pixel_oracle.py` (stdlib pura: 0% negro). Captura
  de evidencia: `demo/captura_final.png`; resumen en
  `tests/ultima_corrida.log`.
- Coste medido (oráculo y demo, `-O2`): dump+reload INI de 64 ajustes =
  0.010–0.028 ms; vía binaria = 0.017–0.024 ms. Contrato: ≤ 0.05 ms.

## Dependencias

- **gsave (13)** — SOLO la demo, por API pública (`GSv_PutBlock/GetBlock/
  Load/Commit`). El núcleo y el oráculo no dependen de nada: gconf NO
  persiste (gsave ya da atomicidad, CRC y espejo; el laboratorio no duplica).

## Documentación

- `docs/MOTOR.md` — método de los dos mundos: qué se toma de los motores
  modernos (schema, validación en frontera, hot-reload con callbacks) y qué
  de la era (INI de una pasada, clamp silencioso, presupuestos fijos), qué
  se descarta y por qué. Leelo ANTES de tocar el núcleo.
- `ESTADO.md` — unidades cerradas con evidencia y siguiente paso.

## Uso típico

```c
GC_Init(NULL);                       /* o cfg con presupuesto propio */
GC_Define("video.vsync", GC_BOOL, 1, NULL, 0, 0);
/* ... el juego lee GC_Get* cada frame (O(1), cero coste) ... */
GC_ReloadText(texto_del_usuario);    /* cuando el juego decide */
if (quieroGuardar) {
    uint32_t n = GC_DumpOverrides(blob, sizeof blob);
    GSv_PutBlock("config", 1, blob, n);
}
GC_Shutdown();
```

## API pública completa

El flujo principal (Init → Define → Set/Get → ReloadText/Dump → Shutdown)
está en "En 10 líneas". Resto de la superficie (referencia canónica:
`src/gconf.h`):

| Símbolo | Papel |
| --- | --- |
| `GC_Type` | tipo declarado del ajuste (introspección del schema) |
| `GC_SetFloat` / `GC_SetBool` / `GC_SetStr` | escritura de sesión con validación y mode (clamp/strict); `Str` copia hasta `GC_MAX_STR` |
| `GC_GetFloat` / `GC_GetBool` | lectura O(1) del valor vigente con defecto por llamada |

## Garantías (verificadas por el oráculo)

El schema es la LEY: leer o escribir un ajuste no declarado es error
explícito (`GC_ERR_NOT_FOUND`), nunca silencio. Validación en la frontera
con modo parametrizable (clamp satura; strict rechaza). Tres capas de
autoridad (default del schema ← override ← sesión) y reset que vuelve a
fábrica sin overrides fantasma (`GC_Reset`/`GC_ResetAll`). Hot-reload
explícito con callbacks al aplicar. INI tolerante: línea inválida o clave
desconocida se SALTA con conteo (`badLines`/`unknown` en stats), nunca
aborta el archivo. Overrides binarios compactos solo con lo no-default.
Lectura O(1) por id. Coste: 64 ajustes, INI dump+reload 0.0267 ms, binario
0.0169 ms. ASAN+UBSAN limpio (U58).

## Límites honestos (v0.1)

Strings de hasta 63 bytes (`GC_MAX_STR`); sin tipos anidados, listas ni
structs (un ajuste = un escalar). Sin persistencia propia: gsave (13) ya da
atomicidad, CRC y espejo — no se duplica. INI plano sin secciones
(clave = valor). Un solo hilo, un solo bus (singleton como todo el
laboratorio). Detalles: docs/MOTOR.md.

## Presupuesto (pase F0, medido 2026-12-18, -O2, límite duro en
## tests/test_f0.c; bajo ASan los límites van x10)

- Ciclo INI completo (GC_DumpText + GC_ReloadText, 64 ajustes):
  **0.011 ms** (límite 0.05).
- Ciclo binario (GC_DumpOverrides + GC_LoadOverrides, 64 ajustes):
  **0.005 ms** (límite 0.05).
- GC_GetInt (lectura O(1)): **0.000001 ms/op** (límite 0.001; 1M lecturas).
- GC_SetInt con 4 oyentes registrados: **0.000090 ms/op** (límite 0.001;
  1M sets con callbacks).

Oráculo F0: 25 checks + golden de invariantes SIN timings (FNV
3470440936, 3 corridas idénticas, idéntico bajo ASan/UBSan); suite
íntegra 118 checks + demo 7/7. Corrección del pase: un Set idéntico ya
aplicado ya NO dispara callbacks de cambio (notify solo si el valor
vigente cambia o pasa de default a override). Referencias y diseño:
docs/REFERENCIAS.md, docs/DISENO.md.

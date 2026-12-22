# gconsole — módulo NUEVO (catálogo §6.10 F0 #9): consola de desarrollador

Cvars con flags de semántica + comandos + DESPACHADOR ÚNICO (línea →
cvar → comando → error, SIEMPRE con causa en el log) + log ring FIFO.
Núcleo C99 headless: sin I/O, sin render, sin malloc; tokenizador y
parseo propios SIN locale (determinismo H2 de la casa). La capa `~`/render
es F1 (raylib); el puente a gconf es F1 SOLO por API pública. Compile-out
`-DGCN_DISABLED`.

## Uso mínimo

```c
GCConsole c;
GCN_Init(&c);
GCN_CvarRegister(&c, "g_gravedad", "800", 0);
GCN_CvarRegister(&c, "sv_version", "0.1", GCN_F_READONLY);
GCN_CvarRegister(&c, "god", "0", GCN_F_CHEAT);
GCN_CvarRegister(&c, "cheats", "0", 0);
GCN_CmdRegister(&c, "spawn", cmd_spawn, NULL);

GCN_Execute(&c, "g_gravedad");        /* log: cvar g_gravedad = 800 */
GCN_Execute(&c, "g_gravedad 600");    /* log: cvar g_gravedad <- 600 */
GCN_Execute(&c, "spawn orco 3");      /* log: cmd spawn (3 tokens) */
GCN_Execute(&c, "tp 10 20");          /* -1, log: err: desconocido tp */

char l[GCN_LOG_LINE];
GCN_LogLine(&c, i, l, sizeof l);      /* línea i en orden de llegada */
```

## Verificación (oráculo F0, `make test`)

- `test_gconsole_f0` (gtest): 73 checks, 0 fallos — registro con
  rechazos (duplicado, colisión cvar/comando, nombre inválido), parseo
  sin locale (int/float/bool, basura = defecto), flags readonly/cheat
  (cheats 1 habilita, por consola Y por API), callback de cambio por
  cvar, modified contable, despachador único con log exacto línea a
  línea, ring FIFO con descarte contable, gemelos memcmp del ring
  completo, golden del digest (gcn_digest_v1.txt), fuzz 20k con modelo
  espejo de techos.
- `test_gconsole_ghost`: compile-out `-DGCN_DISABLED` (8 checks).
- Demo headless `make f0demo`: 6/6 fases DEMO_OK.
- ASan+UBSan limpio en 3 binarios.
- Presupuesto (GT_Budget, fecha en ESTADO.md): 9 Execute + 1 Log por
  frame ≤ 0.10 ms.

## Contrato de errores

-1 = argumentos nulos, duplicado/colisión, id inválido, readonly, cheat
sin `cheats 1`, línea desconocida. Todo rechazo de Execute registra su
causa en el log (la consola nunca calla).

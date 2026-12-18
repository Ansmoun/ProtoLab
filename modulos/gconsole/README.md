# gconsole — consola de desarrollador (F2 #9, catálogo §6.10)

Consola con buffer de ENTRADA encolado que se ejecuta drenando línea a
línea (T1: Cbuf_Execute) y DESPACHADOR ÚNICO: comando integrado → comando
del host → cvar de gconf (`nombre valor` = set, `nombre` = print) →
desconocido contable. 8 comandos base integrados (help, list, set, reset,
echo, historial, stats, clear); tp/spawn/reload/budget los registra el
host. Autocompletado strcmp asc, historial anillo (16) y salida anillo
(64) con descarte contable. El schema de gconf es la ÚNICA fuente de
cvars (G5: el registro es la ley): set pasa por su validación
(clamp/strict), la consola no duplica flags ni registro. Núcleo C99 sin
raylib, pools fijos (~30 KB), cero malloc, sin reloj ni azar, determinista.

## Uso

```c
GC_Init(0);                                   /* schema de gconf */
GC_Define("gravedad", GC_FLOAT, 9.8, 0, 0, 100);
GCN_Init();
GCN_Registrar("tp", cmd_tp, 0);               /* comandos del host */

GCN_Enviar("set gravedad 20.5");              /* encola (dos fases) */
GCN_Enviar("tp 1 2 3");
GCN_Ejecutar();                               /* drena línea a línea */
for (uint32_t i = 0; i < GCN_SalidaCount(); ++i)
    ui_linea(GCN_SalidaAt(i));                /* la UI consume el anillo */
```

## Verificación

- `make test`: oráculo gtest 95 checks (cola FIFO con recorte a 127 y
  techo 32 contable, orden de despacho sin sombras, set por tipo exacto
  con clamp del schema y reset, historial anillo 16, salida anillo 64 con
  descarte, autocompletado asc con techo 8 y total real) + fuzz 20k con
  modelo espejo (cola + anillos + despacho) + golden de sesión SIN
  timings (tests/golden/gconsole_f0_sesion.golden, SHA fedcb7bb, 3
  corridas idénticas e idéntico bajo ASan/UBSan).
- `make asan`: lo mismo bajo ASan+UBSan (0 errores).
- `make demo`: demo headless 16/16 fases EXIT 0.
- Presupuestos (GT_Budget, gcc -O2, medidos 2026-12-18): Ejecutar 32
  líneas ≤ 0.10 ms; Autocompletar ≤ 0.02 ms. Holgura ASan ×10.
- Evidencia: tests/ultima_corrida.log.

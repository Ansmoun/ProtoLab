# gconsole — DISEÑO (unidad F2 #9, catálogo §6.10)

## Alcance

Consola de desarrollador: buffer de ENTRADA (se encola texto, se ejecuta
drenando línea a línea), DESPACHADOR ÚNICO (comando registrado → si no,
cvar de gconf), 8 comandos base integrados, comandos del host registrables
(tp, spawn, reload, budget...), autocompletado determinista, historial
anillo y buffer de SALIDA anillo. Núcleo C99 SIN raylib; DEPENDE de gconf
para las cvars vivas (el schema de gconf es la única fuente de verdad —
G5); pools fijos (~30 KB), cero malloc, sin reloj ni azar, determinista.

## API (gconsole.h)

```c
#define GCN_MAX_LINEA     128  /* bytes por línea encolada */
#define GCN_MAX_COLA       32  /* líneas encoladas pendientes */
#define GCN_MAX_SALIDA     64  /* líneas de salida (anillo) */
#define GCN_MAX_COMANDOS   32  /* comandos del host registrables */
#define GCN_MAX_HISTORIAL  16  /* anillo de historial */
#define GCN_MAX_COMPLETAR   8  /* tabla de autocompletado */
#define GCN_MAX_ARGC        8  /* tokens por línea */

typedef enum {
    GCN_OK = 0,
    GCN_ERR_ARGS,
    GCN_ERR_LLENO,
    GCN_ERR_ESTADO
} GCN_Result;

typedef void (*GCN_ComandoFn)(int argc, char* argv[], void* ud);
                                     /* argv[0] = nombre; args crudos */

void GCN_Init(void);
void GCN_Shutdown(void);

/* entrada: encolar y drenar (T1: Cbuf_Execute) */
GCN_Result GCN_Enviar(const char* linea);   /* encola (recorta a 127) */
GCN_Result GCN_Ejecutar(void);              /* drena la cola completa */

/* comandos del host (despachados ANTES que las cvars) */
GCN_Result GCN_Registrar(const char* nombre, GCN_ComandoFn fn, void* ud);

/* salida anillo: la UI la consume; índice 0 = la más antigua viva */
uint32_t    GCN_SalidaCount(void);
const char* GCN_SalidaAt(uint32_t i);       /* 0..count-1, o NULL */
uint32_t    GCN_DescartesSalida(void);      /* líneas perdidas por anillo */

/* historial anillo de líneas EJECUTADAS (no encoladas sin ejecutar) */
uint32_t    GCN_HistorialCount(void);
const char* GCN_HistorialAt(uint32_t i);    /* 0 = más antigua viva */

/* autocompletado: nombres (comandos + cvars) con el prefijo, strcmp asc */
uint32_t    GCN_Autocompletar(const char* prefijo,
                              const char* out[GCN_MAX_COMPLETAR]);

/* métricas (T1: modified bitmask a escala de consola) */
uint32_t    GCN_Cambios(void);        /* sets de cvar exitosos */
uint32_t    GCN_Desconocidos(void);   /* líneas sin comando ni cvar */

const char* GCN_ResultStr(GCN_Result r);
```

## Los 8 comandos base (integrados)

1. `help` — lista comandos (host + integrados) en orden strcmp asc.
2. `list` — cvars del schema de gconf: nombre, tipo, valor vigente (asc).
3. `set <cvar> <valor>` — por tipo del schema (SetInt/SetFloat/SetBool/
   SetStr); usa la validación de gconf (clamp/strict); error tipo →
   salida de error; éxito → GCN_Cambios()++ y salida `cvar = valor`.
4. `reset <cvar>` — GC_Reset; salida `cvar = default`.
5. `echo <texto...>` — resto de la línea cruda a la salida.
6. `historial` — vuelca el anillo de historial.
7. `stats` — líneas ejecutadas, cambios, desconocidos, descartes.
8. `clear` — vacía el buffer de salida.

tp/spawn/reload/budget los REGISTRA el host con GCN_Registrar (demo y
oráculo los registran; el despachador es único y compartido — T1).

## Semántica exacta

- **Dos fases (I1)**: Enviar SOLO encola (recorta a 127 bytes honesto,
  cola llena = LLENO contable en stats, la línea se PIERDE con rastro);
  Ejecutar drena FIFO línea a línea. Ejecutar con cola vacía = OK no-op.
- **Despacho único (I2)**: por línea: tokenize por espacios (máx 8
  tokens; el excedente se pega al último token — la línea NUNCA se
  trunca a medias); orden: (1) comando integrado, (2) comando del host,
  (3) cvar de gconf: `nombre valor` = set, `nombre` solo = print;
  (4) desconocido → salida `desconocido: X` + contador.
- **cvars vivas (I3)**: única fuente gconf; set valida por tipo y modo
  del schema; print muestra el valor VIGENTE (override si existe).
- **Historial (I4)**: anillo 16; entra la línea ejecutada (original, no
  tokenizada); anillo lleno descarta la más vieja (contable).
- **Salida (I5)**: anillo 64 líneas × 127 bytes; escribir con anillo
  lleno descarta la más vieja (contable en DescartesSalida).
- **Autocompletar (I6)**: prefijo vacío = todos; techo 8 (LLENO →
  devuelve los primeros 8 strcmp-asc y el host lo sabe por el retorno:
  count = min(matches, 8); se devuelve el TOTAL de matches para paginar).
- **Determinismo (I7)**: sin reloj ni azar; misma sesión → mismos bytes
  de salida (golden de la salida completa SIN timings).
- **Args honestos (I8)**: punteros NULL = ARGS; Registrar duplicado =
  LLENO-reemplazo NO: se rechaza con LLENO (sin sorpresas); línea vacía
  o de espacios = no-op OK (no entra al historial).

## Invariantes verificadas (oráculo)

- Cola FIFO exacta; recorte a 127; techo 32 con descarte contable.
- Despacho: integrado > host > cvar > desconocido; un comando del host
  puede sombrear a un integrado NO (integrados ganan — orden fijo).
- set por tipo exacto; clamp/strict respetan el modo de gconf; cambios
  contados; reset vuelve al default.
- Autocompletar: unión comandos+cvars, strcmp asc, techo 8 con total.
- Historial anillo con descarte de viejas; salida anillo con descarte.
- Fuzz 20k modelo espejo (cola + despacho + conteos + historial).
- Presupuestos GT_Budget: Ejecutar 32 líneas ≤ 0.10 ms; Autocompletar
  ≤ 0.02 ms. Holgura ASan ×10; bajo sanitizadores SOLO reporte si la
  varianza lo pide (precedente gsprite/gmesh/gdraw).

## Fuera de alcance (descartes)

Alias/scripts, comillas, consola remota, persistencia de historial,
markup de salida (ver REFERENCIAS).

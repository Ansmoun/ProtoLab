# gprofile — Diseño (puerta 2)

Ficha de creación completa ANTES de código (regla de la casa). Ficha catálogo
§6.10 #7 (F2): mínimo = zonas jerárquicas con presupuesto, top-10, overlay;
techo = flame graph textual, golden de perfil. Referencias adoptadas: B1
(stats planas consultables, presupuesto barato), F1 (self vs total, presupuesto
publicado), H2 (pila Begin/End, cero malloc, reporte texto golden-able), T2
(volcado de estado como texto).

## 1. API pública (gprofile.h, v0.1.0)

```c
typedef struct GFPZoneStats {
    const char* nombre;   /* nombre internado (apunta al registro, no copia) */
    unsigned    llamadas; /* llamadas a Begin cerradas con End en el frame */
    unsigned long long total_ns; /* tiempo inclusivo acumulado del frame */
    unsigned long long self_ns;  /* total - hijos (exclusivo) */
    unsigned long long max_ns;   /* peor inclusivo de una sola zona */
} GFPZoneStats;

int  GFP_Init(void);              /* 0 ok; -1 si ya inicializado */
int  GFP_Begin(const char* nom);  /* 0 ok; <0 error (NULL, tabla llena, sin Init) */
int  GFP_End(void);               /* 0 ok; <0 si pila vacía o sin Init */
int  GFP_FrameBegin(void);        /* 0 ok; <0 si pila no vacía (error, no UB) */
int  GFP_FrameEnd(void);          /* cierra frame: calcula self, resetea pila; <0 si pila vacía permitido NO: error si sin Init */
int  GFP_ZonaId(const char* nom); /* id estable del nombre internado; <0 si no existe */
const GFPZoneStats* GFP_ZoneStats(int id); /* NULL si id inválido */
int  GFP_Top(GFPZoneStats* out, int max);  /* top-10 pedido: orden DESC por self_ns; devuelve n escritos */
long GFP_Report(char* buf, size_t cap);     /* overlay determinista; devuelve long Written (>=0) o -1 si cap insuficiente */
void GFP_Reset(void);                       /* borra zonas, pila y reloj custom (vuelve al reloj de plataforma) */
void GFP_SetClock(unsigned long long (*fn)(void*), void* ud); /* reloj inyectable (pruebas); NULL = plataforma */
int  GFP_Profundo(void);            /* profundidad actual de la pila (overlay/diagnóstico) */
```

Errores COMO VALORES: ninguna función hace UB ni aborta; los errores negativos
se documentan por código (-1 sin Init, -2 NULL, -3 tabla llena, -4 pila vacía,
-5 anidamiento inválido).

## 2. Límites (fijos, cero malloc)

- GFP_MAX_ZONAS 64 (nombres internados únicos; Begin con nombre nuevo beyond 64 → -3).
- GFP_MAX_PROFUNDA 32 (Begin beyond → -3; la pila es un array fijo).
- GFP_MAX_FRAME_NS: sin techo artificial; u64 desde el reloj.
- Sin hilos: el profiler es de UN hilo (el del juego), como el mínimo de la ficha.

## 3. Determinismo

- Reloj: por defecto el de plataforma; `GFP_SetClock` permite reloj falso
  determinista en las pruebas (misma disciplina que el reloj falso de telemetry).
  Con reloj falso, dos corridas idénticas producen `GFP_Report` byte a byte idéntico.
- `GFP_Report` es PURO: no toca el reloj, no muta estado; ordena por
  (self_ns DESC, nombre ASC) con desempate estable — mismo estado = mismo texto.
- self_ns se calcula al cerrar frame: self = total - suma(total de hijos directos).
  Aritmética entera u64, sin FP: sin deriva.

## 4. Presupuestos (GT_Budget, límites DUROS medidos a -O2)

- Begin+End emparejados (zona hoja): ≤ 0.0005 ms.
- GFP_FrameEnd con 64 zonas: ≤ 0.002 ms.
- GFP_Report top-10: ≤ 0.005 ms.
- Holgura ASan documentada: ×10 en el carril ASan (método de la casa:
  a -O1+ASan el check de presupuesto pasa a reporte o se certifica a -O2).

## 5. Goldens

- tests/golden/perfil_reporte_v1.txt: reporte de una escena fija (3 zonas
  anidadas + 2 hojas, reloj falso) byte a byte.
- tests/golden/fuzz_estado_v1.bin: estado final del fuzz (12k ops con modelo
  espejo) byte a byte.

## 6. Invariantes que el fuzz vigila

- Begin/End emparejados: toda End cierra el Begin más reciente (LIFO);
  GFP_Profundo vuelve a 0 tras cada frame.
- id de zona estable: el mismo nombre devuelve el mismo id siempre.
- self ≤ total en toda zona, siempre (enteros, sin underflow).
- suma de self de las zonas raíz == total del frame (partición exacta).
- Top ordenado: self DESC, nombre ASC en empate.
- Report idempotente: dos llamadas seguidas sin cambios de estado = mismo buffer.
- Errores como valores: NULL, tabla llena y pila vacía devuelven códigos, jamás tocan memoria.

## 7. Overlay

El mínimo de la ficha exige overlay: `GFP_Report` ES el overlay en texto
(la capa fina de render es del consumidor; precedente gnet/gstream: el módulo
entrega el dato, la demo lo pinta en HUD). La demo headless valida el overlay
contra el reporte esperado.

## 8. Techo (NO entra en estas 8 puertas)

Flame graph textual (render de la pila completa con barras ASCII) y golden de
perfil de una escena larga. Se apuntan como trabajo futuro del módulo.

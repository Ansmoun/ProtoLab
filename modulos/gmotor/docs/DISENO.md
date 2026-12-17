# gmotor — DISEÑO F0: servicios declarativos + snapshot/restore (puerta 2)

Escrito ANTES del código (roadmap puerta 2). Extiende el contrato
congelado v0.1.0 SIN romperlo: nada de lo existente cambia de firma.

## 1. Servicios declarativos de update

Puntos de enganche del host que corren UNA vez por Tick, después de
los updates y antes de devolver (post-update, pre-draw). El orden es
la declaración (mismo criterio que GMF para el render).

```c
#define GM_MAX_SERVICIOS 16

typedef void (*GM_ServiceFn)(GMotor* m, int updates, void* ud);

typedef struct GMServiceDef {
    const char*   nombre;   /* id único en la lista (duplicado = error) */
    GM_ServiceFn  fn;       /* recibe updates ejecutados este Tick      */
} GMServiceDef;

/* Congela la lista (copia). Duplicados/NULL/n>16 = GM_ERR_ARG.
   Llamable solo antes del primer Tick (después = GM_ERR_ARG). */
GMResult GM_SetServices(GMotor* m, const GMServiceDef* svcs, int n);
```

- Ejecución (en GM_Tick, tras el bucle de updates):
  `for i in 0..n: svcs[i].fn(m, n_updates, m->ud)`.
- `n_updates` = número de updates ejecutados ESTE Tick (0 si dt
  despreciable): el servicio decide con datos, no con heurísticas.
- Contador nuevo en GMStats: `services` (u64, llamadas acumuladas).
- Errores como valores; nada de exit; sin malloc (la lista se copia
  al struct, buffer fijo).

## 2. Snapshot/Restore del estado del motor

Serialización bit-exacto del estado PROPIO del bucle (handmade-hero
H2), layout fijo little-endian, doubles como sus bits (u64):

```c
#define GM_SNAPSHOT_VERSION 1u

typedef struct GMSnapshotHeader {
    uint32_t magic;      /* 'G','M','S','N' = 0x4E534D47 */
    uint32_t version;    /* GM_SNAPSHOT_VERSION          */
    uint32_t bytes;      /* tamaño total del snapshot    */
    uint32_t reserved;   /* 0                            */
} GMSnapshotHeader;

size_t   GM_SnapshotSize(void);                     /* tamaño fijo      */
GMResult GM_Snapshot(const GMotor* m, void* buf, size_t cap);
GMResult GM_Restore(GMotor* m, const void* buf, size_t cap);
```

### Qué serializa (y qué NO)
- SÍ: `hz_step` (bits f64), `max_updates`, `first_dt_zero`,
  `first_tick_done`, `quit_requested`, `exit_code`, `acc` (bits f64),
  `alpha` (bits f64), stats completos (`ticks/updates/draws/services`
  u64, `dt_max` bits f64), y hash FNV-1a de la lista de servicios
  declarada (integridad: Restore falla si el host declaró otra lista).
- NO: `cbs`, `ud` (del host; punteros prohibidos en estado
  serializado, §4.2.2). Restore exige GM_Init previo del host con los
  callbacks ya puestos.

### Contrato de Restore
- `cap != GM_SnapshotSize()` → `GM_ERR_ARG`.
- magic/version equivocados → `GM_ERR_ARG` (fail-visible, H2).
- hash de servicios distinto del declarado → `GM_ERR_ARG`.
- En verde: estado RESTAURADO bit a bit; dos gemelas que parten del
  mismo snapshot y reciben la misma secuencia de dt terminan con
  estados memcmp-idénticos (test A/B del oráculo).

### Errores
- `GM_OK` / `GM_ERR_ARG` (ya existente). Nada nuevo: los casos de
  snapshot/restore mapean a GM_ERR_ARG con chequeos exactos.

## 3. Qué NO hace esta unidad
- No serializa el estado del JUEGO (gsave, P-15).
- No persiste a disco (el host escribe el buffer donde quiera).
- No cambia el orden observable clásico load→update*→render→quit.
- No prioridades numéricas de servicios (orden = declaración).

## 4. Límites
- Máximo 16 servicios; nombres ≤ 31 chars + NUL (copiados a buffer
  fijo); snapshot de tamaño fijo `GM_SnapshotSize()` (~96 bytes).
- Los servicios no pueden pedir quit re-entrante con veto cambiado a
  mitad de Tick: quit_request se consulta al INICIO del siguiente
  GM_ShouldExit (comportamiento existente, sin cambios).

## 5. Presupuesto (a medir, puerta 5)
- Snapshot+Restore (par): ≤ 0.05 ms (límite duro en el oráculo con
  GT_Budget; se espera O(100) ns — es memcpy de ~96 bytes + FNV).
- Servicios: overhead ≤ 0.01 ms por Tick con 8 servicios vacíos.
- El presupuesto de Tick existente no cambia: los servicios son
  llamadas directas O(1) del host, su coste se suma al del juego.

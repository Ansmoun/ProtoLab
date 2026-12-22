# gassets — REFERENCIAS F0 (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta para el pase F0
(**handles con referencia contada, paquetes, carga asíncrona** — hueco de
roadmap §1.2). La base documental vive en `docs/ENGINE.md`; formato de la
puerta 1. El cuartel no tiene ficha propia de gassets: se citan los
módulos emparentados (gpack es su par de empaquetado).

## Fuentes estudiadas

| Fuente | Qué miraba | Qué adopta gassets |
|---|---|---|
| `bgfx/` (handles de 16 bits con GENERACIÓN para detectar stale) | cómo se referencia un recurso vivo sin punteros colgantes | ADOPTA: handle = (id, versión, generación); `GA_Acquire` sube refcount y `GA_Release` lo baja; un handle de una versión vieja se detecta (stale) en lugar de leer bytes equivocados. |
| `godot/` (Resource: refcounted, load/unload automático) | propiedad del recurso | ADOPTA la semántica: mientras refcount > 0 el contenido publicado NO se considera desechable; el HOST decide descartar, el núcleo solo cuenta (el núcleo jamás libera bytes por su cuenta — el dueño es la arena). |
| `gpack/` (ficha cuartel: paquetes GPK2 con deduplicación) | empaquetado y descarga | ADOPTA el CONTRATO de bundle serializable (nombres + bytes + dependencias en un buffer plano, orden determinista) que luego gpack puede transportar; la deduplicación queda en gpack, no aquí. |
| `gsave/` (serialización compacta con CRC de formato) | formato de bundle | ADOPTA el estilo: cabecera mágica + versión + contadores; buffer plano diffable, golden byte a byte del serializado. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | determinismo | La "carga asíncrona" del núcleo NO usa hilos ni reloj: cola de peticiones (Request → Fulfill en el orden que el host decida). Determinista por construcción; los hilos reales son dominio de gjob y viven FUERA del núcleo. |
| `verificacion/*` (práctica de la casa) | verificación | Oráculo gtest (números exactos), golden del bundle, fuzz con modelo espejo, presupuesto GT_Budget. |

## Qué se adopta (resumen del pase F0)

1. **Handles con refcount**: `GA_Acquire/Release/Refs` + lectura de bytes
   por handle con detección de versión vieja (stale).
2. **Bundles**: `GA_BundleSerialize` (asset → buffer plano) y
   `GA_BundleLoad` (buffer → registro + publish atómico, orden de id).
3. **Asíncrono sin hilos**: `GA_Request(id)` encola; `GA_Fulfill(id,
   bytes, size)` publica; `GA_Pending(id)` consulta. El host del mundo
   real conecta esto con gjob/archivos; el núcleo solo lleva el estado.

## Qué se descarta y por qué

- **Refcounting que libera memoria**: la arena del núcleo no libera por
  asset (los bytes viven hasta Shutdown o reescritura); el refcount es
  CONTRACTO de uso, no gestor de memoria — evita malloc sorpresa en
  rutas de frame.
- **Carga asíncrona con hilos dentro del núcleo**: los jobs son de gjob;
  un núcleo sin hilos es verificable y determinista (requisito gnet).
- **Cache LRU / descarga de assets**: no hay presión de memoria medida
  que lo pida; el hot-reload por versión ya cubre el ciclo de vida de la
  era.
- **Deduplicación de contenido en el bundle**: pertenece a gpack
  (GPK2); duplicar aquí rompe la frontera de módulos.

## Licencias

Núcleo C99 propio. Fichas: lectura-concepto (Godot MIT, bgfx BSD,
concepto-con-cita de rutas).

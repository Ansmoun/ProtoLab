# gassets — DISEÑO F0 (puerta 2, testamento v1.0)

Contrato verificable del pase F0. El PORQUÉ vive en `docs/MOTOR.md` y
`docs/REFERENCIAS-F0.md`. Fuente de verdad: `src/gassets.h`. API v0.2.0
INTACTA: todo aditivo.

## 1. Handles con referencia contada

- `GA_Handle GA_Acquire(int id)` — sube refcount del asset y devuelve
  handle empaquetado `{id, versión actual, generación}` (uint64; 0 =
  inválido). `GA_Release(GA_Handle)` lo baja.
- `const void* GA_HandleBytes(GA_Handle h, uint32_t* sizeOut)` — bytes
  SOLO por handle: si la versión del handle no es la vigente → NULL +
  `GA_ERR_STALE` (nuevo código de error): el consumidor re-adquiere y
  ve la versión nueva; jamás lee bytes a medias.
- `uint32_t GA_Refs(int id)` — refcount actual (0 = sin interesados).
- El refcount es CONTRATO de uso, no gestor de memoria: la arena no
  libera por asset (los bytes viven hasta Shutdown/reescritura).
- `GA_Acquire` de id inexistente → handle 0 (sin crear assets
  fantasma).

## 2. Bundles serializables

- `uint32_t GA_BundleSerialize(const int* ids, uint32_t n, uint8_t* buf,
  uint32_t cap)` — vuelca los assets pedidos a un buffer PLANO:
  cabecera mágica `GAB1` + versión + n + por asset {nombre, versión,
  size, bytes, deps}. Orden de escritura: id ASC. 0 si no cabe.
- `int GA_BundleLoad(const uint8_t* buf, uint32_t len)` — registra y
  publica TODOS los assets del bundle (atómico: si algo falla no aplica
  nada), respetando dependencias. Devuelve el número cargado o
  GA_ERR_*. El buffer es formato estable → golden byte a byte.
- Deps del bundle: si la causa no está en el bundle ni registrada, la
  arista se omite (misma política tolerante de `GA_LoadBindings`).

## 3. Carga asíncrona sin hilos

- `GA_Result GA_Request(int id)` — marca el asset PENDING y lo encola
  (orden FIFO de petición). `bool GA_Pending(int id)`.
- `GA_Result GA_Fulfill(int id, const void* bytes, uint32_t size)` —
  publica (igual que `GA_Publish`: sube versión, propaga suciedad
  transitiva) y saca el asset de pendientes.
- `GA_Cancel(id)` — saca de pendientes sin publicar.
- El núcleo NO lanza hilos: el host conecta Request/Fulfill con gjob y
  archivos. Determinista: mismo orden de Fulfill = mismas versiones.

## 4. Presupuestos y verificación

- Franja §5: gstream+gassets ≤ 0.20 ms/frame de IO. Contrato duro
  propio: BundleSerialize de 64 assets ≤ 0.05 ms; BundleLoad de 64
  assets ≤ 0.10 ms; Acquire/Release ≤ 0.0001 ms (GT_Budget).
- Oráculo (`../../../test/gassets/test_gassets_f0.c`): refcount exacto (acumular
  adquirir, liberar, stale tras Publish, GA_Refs), bundle roundtrip
  (serialize → Shutdown → Init → load → bytes iguales + versiones +
  deps vivas), bundle truncado/corrupto rechazado sin aplicar nada,
  Request/Fulfill/Cancel con orden FIFO y suciedad transitiva, goldens
  (bundle byte a byte), fuzz con modelo espejo, presupuesto.
- Demo headless (`../../../examples/gassets/demo_gassets_f0.c`): ciclo completo de la era —
  registrar, adquirir, publicar v2, stale handle, bundle a/desde buffer,
  petición asíncrona cumplida.

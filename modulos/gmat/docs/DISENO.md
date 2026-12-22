# DISEÑO — gmat v0.3.0 (pase F0, 2026-12-18, BRAVO)

Puerta 2 del testamento, ESCRITO ANTES DEL CÓDIGO. Base: v0.2.0 (registro
de materiales + cola con sort key 64 + radix estable + cache de estado +
cadena next_pass). Esta unidad cierra la ficha F0 del catálogo §1.1:
**modelo de shading unificado, uniforms reflejo de la API, instancias de
material**. C99 puro, cero malloc tras Init, storages del host.

## 1. Modelo de shading unificado (F1/G2: el material escoge el modelo)

```c
typedef enum GMatShading {
    GMAT_SH_UNLIT   = 0,   /* sin luz: color puro (HUD, FX, decals)      */
    GMAT_SH_LAMBERT = 1,   /* difuso N·L                                 */
    GMAT_SH_PHONG   = 2    /* difuso + especular (shininess)             */
} GMatShading;
```

- `GMatDef` gana el campo `GMatShading shading` (default del registro:
  UNLIT, compatibilidad con los 3 registros v0.2 existentes en tests).
- El shading entra al HASH de estado (`GMAT_StateHash`): dos materiales con
  igual raster-state pero distinto shading SON cambio de pipeline real.
- Techo declarado: 4 modelos (queda 1 slot libre; PBR descartado, F1).

## 2. Uniforms reflejo de la API (F1: reflexión sin compilador)

```c
typedef enum GMatUType {
    GMAT_U_FLOAT = 1, GMAT_U_VEC2 = 2, GMAT_U_VEC3 = 3, GMAT_U_VEC4 = 4
} GMatUType;                       /* el valor del enum = nº de floats */

typedef struct GMatUniformDesc {
    const char* name;    /* nombre canónico (el backend busca por él)   */
    GMatUType   type;
    uint8_t     slot;    /* offset en floats dentro del bloque [0,15]   */
} GMatUniformDesc;

/* Tabla canónica POR MODELO (dato, no código): devuelve el nº de
 * uniformes y copia el puntero a la tabla estática. */
int GMAT_UniformDescs(GMatShading sh, const GMatUniformDesc** out);
```

Tablas canónicas (bloque de 16 floats por material, slots sin solapar):

- **UNLIT**: `base_color` VEC4@0, `alpha_ref` FLOAT@4 (2 usados).
- **LAMBERT**: `base_color` VEC4@0, `tint` VEC3@4, `alpha_ref` FLOAT@7
  (8 usados).
- **PHONG**: `base_color` VEC4@0, `specular_color` VEC3@4, `shininess`
  FLOAT@7, `tint` VEC3@8, `alpha_ref` FLOAT@11 (12 usados).

API del bloque (valida tipo: n == valor del enum):

```c
GMatResult GMAT_SetUniform(GMatSystem* s, int mat_id, const char* name,
                           const float* v, int n);
GMatResult GMAT_GetUniform(const GMatSystem* s, int mat_id,
                           const char* name, float* out, int n);
/* defaults del modelo escritos en Register (base_color blanco opaco,
 * specular 1,1,1, shininess 32, tint 1,1,1; alpha_ref ESPEJA
 * state.alpha_ref — una sola fuente de verdad para el perforado). */
```

Búsqueda por nombre = recorrido lineal de la tabla (≤4 entradas; sin hash,
determinista y cacheable). Nombre desconocido ⇒ `GMAT_ERR_ARG`.

## 3. Instancias de material (G2: ShaderMaterial sobre base)

```c
typedef struct GMatInst {
    int      base_id;         /* material base (0 = default)            */
    uint32_t override_mask;   /* bit slot: float sobreescrito           */
    float    block[16];       /* bloque heredado + overrides            */
} GMatInst;

GMatResult GMAT_InstInit(GMatSystem* s, GMatInst* storage, int max_insts);
GMatResult GMAT_InstCreate(GMatSystem* s, int base_id, int* out_iid);
GMatResult GMAT_InstSet(GMatSystem* s, int iid, const char* name,
                        const float* v, int n);   /* marca override    */
GMatResult GMAT_InstResolve(const GMatSystem* s, int iid,
                            float out[16]);       /* base + overrides  */
int         GMAT_InstBase(const GMatSystem* s, int iid);
```

- `InstCreate` copia el bloque COMPLETO del base (mask 0: todo heredado).
- `InstSet` escribe en el bloque y marca los bits de los slots tocados;
  el mask es OBSERVABLE (test: resolver sin overrides ≡ base bit a bit).
- `InstResolve` = copia del bloque de la instancia (ya materializado) —
  O(16) fijo, sin depender del base en runtime.
- La cola de sort NO cambia (sigue por material base): las instancias son
  DATOS de uniforms, no unidades de sort (la unificación con gbatch llega
  en F1). `Walk` no las ve.

## 4. Validaciones y errores (sin cambiar los códigos v0.2)

- `SetUniform`/`InstSet`: id/iid en rango, nombre en la tabla del modelo
  del material, n == tipo ⇒ si no, `GMAT_ERR_ARG` sin escribir.
- `InstCreate`: sistema con InstInit, base_id válido ⇒ `GMAT_ERR_ARG`;
  sin hueco ⇒ `GMAT_ERR_FULL`.
- Duplicar nombre canónico en una tabla = bug de la tabla (los tests
  congelan las 3 tablas: nombres, tipos y slots exactos).

## 5. Presupuesto propio (regla §5: medido, no estimado)

El catálogo no asigna celda a gmat (vive dentro de gbatch/render ≤ 1.00
ms). Presupuesto propio declarado y verificado en el oráculo con límite
duro:

| Operación | Presupuesto | Condición |
|---|---|---|
| `GMAT_SetUniform` | ≤ 0.0005 ms/op | 100k ops medias |
| `GMAT_InstResolve` | ≤ 0.0005 ms/op | 100k resolves |
| `GMAT_UniformDescs` | ≤ 0.0001 ms | tabla estática |

## 6. Oráculo (../../../test/gmat/test_f0.c, estilo de la casa)

1. Tablas de uniforms congeladas (3 modelos × {nombre, tipo, slot}).
2. Defaults escritos en Register (bit a bit contra bloque esperado).
3. SetUniform/GetUniform: ida y vuelta por cada uniforme de cada modelo;
   nombre desconocido y n erróneo = error sin escritura.
4. Shading en el hash de estado: mismo raster + shading distinto ⇒
   Walk cuenta transición; igual todo ⇒ no.
5. Instancias: create hereda bloque, set marca mask, resolve ≡ base sin
   overrides (memcmp) y con overrides (valores exactos), errores de rango.
6. Presupuesto: los 3 límites con límite duro (CHECK).
7. Golden: traza canónica (2 materiales + 2 instancias resueltas) a
   `../../../test/gmat/golden/gmat_f0_trace.golden`, byte a byte.

Suite v0.2 intacta (28+25+17). ASan/UBSan en todo.

## 7. Demo

`../../../examples/gmat/demo_gmat.c` (headless, FNV del frame) extendido: 2 materiales con
distinto shading + 2 instancias con overrides; resuelve bloques y los
vierte al frame hash. `../../../examples/gmat/demo_gmat_visual.c`: tinte por instancia
visible (4 rectángulos: base vs instancia por modelo) — el uniforme como
dato sale a pantalla; pixel_oracle verifica los 4 cuadrantes.

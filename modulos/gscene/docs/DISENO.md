# gscene — DISEÑO (puerta 2, ficha de creación catálogo §6.10 #16)

Contrato verificable ANTES del código. Todo lo de aquí se prueba con
números en la puerta 4 o se marca NO-objetivo.

## Modelo

- **hasta 64 nodos**, ids densos estables `0..63` mientras dure la sesión.
  El padre nulo es **-1**; nunca 0. No hay borrado en v1.
- **Nodo**: nombre truncado a 31 chars, parent id, transform local TRS
  (position, quaternion rotation, scale). Quaternion nulo se normaliza a
  identidad; valores NaN/Inf se rechazan.
- **Jerarquía**: `AddNode` exige parent existente o -1. `SetParent` rechaza
  auto-parent y ciclos recorriendo ancestros. `Attach` es sinónimo de
  `SetParent` para cámara/arma/huesos.
- **Transform local**: matriz TRS en row-major (column-vector):
  `T * R * S`, con translation en la última columna. Quaternion se normaliza
  antes de construir R.
- **World transform**: `world(node)=world(parent)*local(node)`; raíces usan
  matriz identidad como padre. `GetWorld` evalúa recursivamente con visita
  máxima de 64 y nunca confía en cachés ocultos.
- **Walk**: preorder padre→hijos, hijos en id ASC; callback `(id,depth,user)`.
  Un callback con retorno distinto de 0 detiene el walk y ese código se
  devuelve. visited mask de 64 bits impide doble visita aunque el estado
  esté corrupto.
- **Dirty (techo F4)**: bitmask de 64 bits. `AddNode` marca el nodo nuevo;
  `SetLocal` y `SetParent` marcan el nodo y todos sus descendientes.
  `GSC_IsDirty` consulta, `GSC_ClearDirty` limpia sólo el nodo y
  `GSC_ClearAllDirty` limpia todo. `GetWorld` y `Walk` no limpian flags.
- **Stats**: nodos registrados, walks, nodos visitados y errores; se
  resetean por walk, sin doble descuento.
- **Dump**: una línea por nodo en id ASC con nombre,parent y TRS local en
  `%.6f`; golden byte a byte. No incluye acumulativos de sesión.

## API pública (contrato — src/gscene.h)

```c
#define GSC_MAX_NODES 64
#define GSC_NAME_MAX 32

typedef struct GSCVec3 { float x, y, z; } GSCVec3;
typedef struct GSCQuat { float x, y, z, w; } GSCQuat;
typedef struct GSCTransform {
    GSCVec3 position;
    GSCQuat rotation;
    GSCVec3 scale;
} GSCTransform;
typedef struct GSCMat4 { float m[16]; } GSCMat4;

typedef struct GSCNodeDef {
    const char *name;
    int parent;
    GSCTransform local;
} GSCNodeDef;

typedef struct GSCStats {
    uint32_t nodesRegistered;
    uint32_t walks;
    uint32_t nodesVisited;
    uint32_t errors;
} GSCStats;

typedef int (*GSCWalkFn)(int id, uint32_t depth, void *user);

enum {
    GSC_OK = 0,
    GSC_ERR_INVALID = -1,
    GSC_ERR_FULL = -2,
    GSC_ERR_CYCLE = -3,
    GSC_ERR_STATE = -4,
    GSC_ERR_CALLBACK = -5
};

int GSC_Init(void);
void GSC_Shutdown(void);
int GSC_AddNode(const GSCNodeDef *def);
int GSC_SetParent(int id, int parent);
int GSC_Attach(int id, int target);
int GSC_SetLocal(int id, GSCTransform local);
int GSC_GetLocal(int id, GSCTransform *out);
int GSC_GetWorld(int id, GSCMat4 *out);
int GSC_Walk(int root, GSCWalkFn fn, void *user);
int GSC_IsDirty(int id);
void GSC_ClearDirty(int id);
void GSC_ClearAllDirty(void);
int GSC_Count(void);
const char *GSC_Name(int id);
int GSC_Dump(char *buf, int cap);
const GSCStats *GSC_Stats(void);
```

| Operación | Éxito | Fracaso documentado |
|---|---|---|
| `AddNode` | id 0..63 | NULL/name vacío/parent inexistente/TRS inválido: `GSC_ERR_INVALID`; 64 nodos: `GSC_ERR_FULL` |
| `SetParent`/`Attach` | 0 | id/parent inválido: `GSC_ERR_INVALID`; auto-parent/ciclo: `GSC_ERR_CYCLE` |
| `GetWorld` | 0 | id malo/NULL: `GSC_ERR_INVALID`; no init: `GSC_ERR_STATE` |
| `Walk` | 0 | root malo: `GSC_ERR_INVALID`; callback falla: su código o `GSC_ERR_CALLBACK` |

## Determinismo y memoria

- Tablas estáticas de 64 nodos; cero malloc en toda la API.
- Mismo registro + mismas operaciones → mismo dump byte a byte. Walk y dump
  nunca iteran hashes ni punteros.
- Matrices se calculan con float y el mismo orden de multiplicación; H2 ×2
  verifica dumps idénticos.

## Presupuesto (límite duro en el oráculo)

- 64 `AddNode` ≤ 0.05 ms (1000 muestras).
- `GetWorld` en cadena de 64 nodos ≤ 0.02 ms (1000 muestras).
- `Walk` de 64 nodos ≤ 0.05 ms (1000 muestras).

## Verificación (puerta 4)

- Oráculo gtest: ids/parent nulo, ciclos, TRS exacto, world jerárquico,
  attach cámara/arma a huesos, walk preorder y callback error, dump golden
  `tests/golden/nodos_v1.txt`, truncado y presupuestos.
- Fuzz ≥ 12k operaciones con modelo espejo de parents/world/walk + H2 ×2.
- ASan+UBSan limpio; demo software con jerarquía y attach visible.
- Bajo ASan los budgets se publican como `GT_ASAN report`; el límite duro se
  certifica en nativo -O2 (método casa).

## Qué NO hace gscene

- No borra nodos, serializa escenas ni carga assets en v1.
- No propaga ready/enter/exit ni eventos; eso queda para unidades posteriores.
- No cachés de world matrices: dirty es notificación de subárbol, no caché;
  `GetWorld` no limpia los flags.
- No duplica ECS de gworld ni animación/IK de ganim.

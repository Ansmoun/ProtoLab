# DISENO — gmath (puerta 2, roadmap §3.2)

Escrito ANTES del código. Este documento es el contrato; el código lo
satisface, no lo negocia.

## 1. Propósito y alcance

Álgebra lineal determinista UNIFICADA del motor (catálogo §6.10 #1, F0):
vec2/3/4, mat4, quat, AABB/OBB, plano, rayo, esfera. Todos los módulos
consumen ESTE header; cada uno deja de traer su álgebra propia.

## 2. Convenciones (cada una afirmada por un check con número exacto)

- C99, sin UB; `-ffast-math` PROHIBIDO (rompe IEEE-754 y el replay;
  contrato HH). `-ffp-contract=off` recomendado para builds críticas.
- Column-major, `float m[16]`, índice `m[col*4 + row]`; v' = M·v (la
  matriz ACTÚA: concat de transformaciones A luego B = B·A).
- Sistema derecho; la cámara mira hacia -Z (convención GL/raylib).
- Quat (x,y,z,w), unitario; multiplicación q1·q2 aplica q2 primero.
- Plano: n·p + d = 0, n unitario; d = -n·p0.
- Rayo: origen + dir NORMALIZADO; t >= 0 delante, t < 0 detrás.
- AABB por min/max; OBB por centro + half-extents + quat.
- NaN/Inf: ninguna operación de gmath los PRODUCE a partir de entradas
  finitas, salvo división por cero explícita, que devuelve el valor
  seguro documentado (ver §5) y NO señala por otro canal.

## 3. API pública completa (firma final, `src/gmath.h`)

```c
typedef struct { float x, y; } GM_Vec2;
typedef struct { float x, y, z; } GM_Vec3;
typedef struct { float x, y, z, w; } GM_Vec4;
typedef struct { float m[16]; } GM_Mat4;          /* column-major */
typedef struct { float x, y, z, w; } GM_Quat;     /* unitario */
typedef struct { GM_Vec3 n; float d; } GM_Plane;  /* n unitario */
typedef struct { GM_Vec3 o, d; } GM_Ray;          /* d unitario */
typedef struct { GM_Vec3 min, max; } GM_AABB;
typedef struct { GM_Vec3 c, he; GM_Quat q; } GM_OBB;
typedef struct { GM_Vec3 c; float r; } GM_Sphere;
```

vec2: `Add Sub Scale Dot LenSq Len Norm Lerp Perp`
vec3: `Add Sub Scale Mul Dot Cross LenSq Len Norm Lerp Min Max`
vec4: `Add Sub Scale Dot`
mat4: `Identity Mul Translate Scale RotX RotY RotZ RotQuat Persp Ortho
LookAt TransformPoint TransformDir TransformVec4 Transpose Invert
InvertRigid`
quat: `Identity FromAxisAngle Mul Conj Norm Slerp RotVec3 ToMat4`
aabb: `FromCenterExtents Center Extents Union ContainsPoint
IntersectsAabb Expand`
obb: `Corners RayIntersect` (slab 3D con orientación por quat)
plane: `FromPointNormal From3Points DistToPoint RayIntersect`
ray:  `At RayAABB RayOBB` (RayAABB/OBB devuelven t por puntero y bool)
sphere: `RayIntersect`

Errores como valores (contrato casa §4.2.7):
- `bool GM_Mat4Invert(const GM_Mat4*, GM_Mat4* out)` — singular =>
  devuelve false y `out` queda Identity; jamás NaN.
- `GM_Vec3 GM_Vec3Norm(GM_Vec3 v, bool* ok)` — v cero => ok=false,
  devuelve (0,0,0). Ídem Norm2 para vec2.
- `bool GM_QuatSlerp(a,b,t,out)` — t fuera de [0,1] se CLAMPEA (no es
  error); entradas no unitarias => false y out=Identity.

Compile-out: `-DGM_DISABLED` deja un header que compila vacío (patrón
de la casa, como RLPG_DISABLED).

## 4. Feature techo (catálogo §6.10 #1)

**SIMD opcional con fallback escalar idéntico**: rutas SSE2 para
`Mul`, `TransformPoint`, `TransformDir` y `Dot4` activables con
`-DGM_SIMD=1` (compile-out; el default es escalar para builds
portables). El oráculo compara byte a byte las salidas SIMD vs escalares
sobre 4096 entradas deterministas: la equivalencia ES el test. En
x86-64 la base es SSE2, así que la verificación corre siempre; en otra
arquitectura el fallback escalar compila y las rutas SIMD se compilan
fuera (guardas `#if defined(__x86_64__) || defined(__SSE2__)`).

## 5. Límites y qué NO hace

- Máximos: ninguno (tipos de valor; sin colecciones).
- NO hace: RNG (es de procedural), geometría dinámica/octree (goctree),
  conversión de formats de mesh (gmesh), matemática de doble precisión
  (motor float32 por presupuesto; double solo en tests como referencia
  analítica), ninguna syscall ni I/O.
- Sin malloc: cero asignaciones en el módulo entero (verificable con
  grep de malloc/calloc/realloc en src/ = 0 y con el oráculo bajo ASan).
- Precisión: las constantes de verificación se derivan de aritmética
  IEEE-754 single exacta (valores binarios exactos o eps 1e-5 para lo
  trigonométrico), jamás de "debería salir esto".

## 6. Máquina de estados

No aplica: módulo de funciones puras sin estado (contrato HH: la
operación es función de sus argumentos, nada más).

## 7. Verificación (puerta 4) y rendimiento (puerta 5)

- Oráculo: checks con números exactos + golden binaria commiteada
  (volcado de 64k floats de un pipeline determinista sembrado con
  xorshift64* interno del TEST) + equivalencia SIMD==escalar + fuzz
  20k iteraciones (invariantes: no NaN/Inf, len(norm(v))≈1, Q·Q⁻¹≈I,
  slerp monotónico, ray t>=0 coherente con el punto) + ASan.
- Regresión: cada bug cazado por el oráculo o el fuzz recibe un check
  con su nombre.
- Presupuesto interno (README con fecha y método, mínimo 1000
  muestras, mínimo de tandas): mat4_mul, transformPoint, quat_slerp,
  quat_toMat4, ray-OBB. Límite duro en el oráculo como en la casa.

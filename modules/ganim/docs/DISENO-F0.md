# ganim — DISEÑO F0 (puerta 2, testamento v1.0)

Contrato verificable del pase F0. El PORQUÉ vive en `docs/MOTOR.md` y
`docs/REFERENCIAS-F0.md`. Fuente de verdad: `src/ganim.h`. API v0.1.1
INTACTA: todo lo de abajo es aditivo y se aplica DESPUÉS del muestreo
v0.1 (samplers/cross-fade) y ANTES de exponer `GAN_GetWorld`.

## 1. Skinning CPU matricial

- `GAN_GetMatrix(int boneId, float out16)` — pose mundial del hueso como
  mat4 column-major del motor (T·R·S compuestos).
- `GAN_SkinPalette(float* out, uint32_t maxBones)` — escribe la paleta
  COMPLETA en orden de hueso (matriz por hueso); devuelve el número de
  matrices escritas. Compuesta en UNA pasada padre→hijo reutilizando la
  composición de `GAN_GetWorld`: coste extra ≈ 1 mul-mat por hueso.
- La paleta es el ÚNICO acoplamiento con el renderer (dato plano, listo
  para subir a GPU o para skinning por vértice en CPU).
- Determinista: mismos comandos + mismo dt = misma paleta byte a byte.

## 2. Blending por capas con pesos

- `GAN_LayerAdd(int clipId, bool loop, float speed, uint64_t mask,
  float peso)` → layerId (-1 si pool lleno/arg inválido).
  - `mask`: bit i = hueso i (64 huesos; 0 = capa sin efecto).
  - La capa muestrea SU clip con su propio tiempo y mezcla
    `lerp(localBase, localCapa, peso)` SOLO en huesos enmascarados,
    ANTES de componer el mundo.
- `GAN_LayerPeso(layerId, peso)` en vivo (clamp 0..1); peso 0 = capa
  inerte sin coste de mezcla (sigue muestreando: barato y simple).
- `GAN_LayerRemove(layerId)` / `GAN_LayerActive(layerId)`.
- Pool fijo: `GANConfig.maxLayers` (0 = 4). La base del cross-fade v0.1
  NO es una capa: las capas van encima de la pose mezclada base.
- Orden determinista: capas aplicadas en orden de layerId ASC.

## 3. IK 2-bone analítico

- `GAN_IKAdd(int boneUpper, int boneLower, float target[3],
  float poleHint[3])` → ikId (-1 arg inválido / pool lleno).
  - Resuelve en el Tick (después de capas, antes de componer mundo):
    ley de cosenos con longitudes REPOSO de los dos huesos; el
    `poleHint` decide el lado del doblez (codo/rodilla) por signo del
    producto triple.
  - El target está en ESPACIO MUNDO del personaje (raíz); el solver
    lo pasa a espacio del padre del upper internamente.
- `GAN_IKTarget(ikId, x, y, z)` en vivo; `GAN_IKPeso(ikId, peso)`
  (mezcla la corrección por peso, 0 = huesos con su pose muestreada);
  `GAN_IKRemove(ikId)`. Pool: `GANConfig.maxIK` (0 = 4).
- Sin iteraciones: solución cerrada, exacta, determinista.

## 4. Eventos de animación

- `GAN_EventAdd(int clipId, float tSec, uint32_t id)` — declara un
  evento EN el clip (orden interno: t ASC, id ASC; duplicados válidos).
- Durante `GAN_Tick`, los eventos con `tAnterior <= t < tActual` (con
  wrap en loops) se emiten a una COLA FIJA (`GANConfig.maxEvents`,
  0 = 32): `GAN_EventCount()`, `GAN_EventAt(i)` →
  `{clipId, tSec, id, samplerId}`. `GAN_EventsClear()` tras consumir
  (o se limpian solos al iniciar el siguiente Tick, como el consume de
  ginput).
- NUNCA callbacks: el juego consume después del Tick. Orden (t, id)
  determinista → replay bit-exacto.

## 5. Presupuestos y verificación

- Franja §5: skinning CPU ≤ **2.00 ms** para 64 humanoides × 21 huesos.
  Contrato duro propio: Tick + capas + IK + paleta de UN humanoide 21
  huesos ≤ **0.10 ms** (GT_Budget); paleta sola ≤ 0.02 ms.
- Oráculo (`../../../test/ganim/test_ganim_f0.c`): paleta vs composición manual
  (números exactos), capa con máscara (huesos no enmascarados
  INTACTOS), peso en vivo, IK ángulos exactos (triángulo conocido),
  eventos en orden con wrap de loop, determinismo ×2, golden de paleta,
  fuzz con modelo espejo, presupuesto.
- Demo headless (`../../../examples/ganim/demo_ganim_f0.c`): guion de ticks mostrando
  capas, IK hacia un target que se mueve y eventos disparados.

## 7. Captura/restauración de pose para ragdoll (extensión)

```c
uint32_t GAN_PoseCapture(GANTransform *localOut, GANTransform *worldOut,
                         uint32_t max);
GANResult GAN_PoseRestore(const GANTransform *local, uint32_t count);
```

- `GAN_PoseCapture` copia la última pose local y/o mundial a buffers del
  caller (no hay malloc nuevo) y devuelve cuántos huesos escribió.
  `max = 0` o ambos punteros NULL = 0.
- `GAN_PoseRestore` exige `count == GAN_BoneCount()` y copia la pose
  local completa; luego recompone la pose mundial con el mismo orden de
  padres que `GAN_Tick`. No cambia rest, samplers, capas ni IK: el
  siguiente Tick sigue su contrato normal.
- El backend de física usa la pose capturada para crear el ragdoll en la
  pose exacta de muerte; ganim no implementa física secundaria.

Verificación: captura local/mundo contra `GAN_GetLocal/GetWorld`,
restauración de una pose modificada y recomposición padre→hijo,
restauración byte a byte de la pose capturada, count/NULL inválidos y
ASan/UBSan.

## 6. gassets F0 (misma unidad, v0.3.0)

Contrato en `../gassets/docs/DISENO-F0.md`: handles con referencia
contada, bundles serializables, peticiones asíncronas sin hilos.

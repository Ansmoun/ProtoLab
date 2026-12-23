# ganim — módulo 2: Animaciones .VRM/.VRMA: esqueleto + lector (BRAVO)

Esqueleto humanoid (tabla de 25 roles VRM como schema), clips de canales
(pos/rot/scale con keyframes en una arena de presupuesto fijo) y samplers
con cross-fade. Un `GAN_Tick(dt)` por frame: muestrea, mezcla con pesos y
compone padres→hijos en UNA pasada. C99 puro, cero malloc tras `GAN_Init`.

## C API façade para backends C++ (ozz / Cal3D)

Los backends externos (ozz-animation, Cal3D) son C++ y viven DETRÁS de
fachadas C puras:

|Fachada C|Backend C++|Librería|
|---|---|---|
|`ganim_ozz.h`|`ganim_ozz.cpp`|`vendor/ozz/` (C++17)|
|`ganim_cal3d.h`|`ganim_cal3d.cpp`|`vendor/cal3d/` (C++11)|

El resto del motor solo incluye los headers `.h` (C puro). Para portar a
un sampler propio sobre glTF/VRM, solo reescribe el backend `.cpp` —
no tocas el resto del motor.

Demo: `src/demo_ganim_capi.c` (C puro, enlaza con `g++` porque los
backends son C++).

## API pública (v0.1.1)

**Alcance v0.1.1:** núcleo de animación + lector .VRM/.VRMA (contenedor
GLB de glTF 2.0: huesos humanoid por nombre, rest desde el TRS del nodo,
animaciones → clips). Fuera de alcance honesto: skinning de vértices,
morph targets, IK, blend trees (documentado en docs/ENGINE.md §6).

## API pública (v0.1.1)

```c
GANConfig cfg = {0};            /* 0 = presupuestos por defecto */
GAN_Init(&cfg); GAN_Shutdown();

/* 1) esqueleto: tabla, no código (el schema es el humanoid de VRM) */
int hips = GAN_DefineBone("hips", -1, GAN_H_HIPS);
int arm  = GAN_DefineBone("arm_r", hips, GAN_H_RIGHT_UPPER_ARM);
GANTransform rest = {{0,1,0},{0,0,0,1},{1,1,1}};
GAN_SetRest(arm, &rest);

/* 2) clips: construcción Begin/Track*/End (el clip se confirma en End) */
int c = GAN_ClipBegin("saludo", 2.0f);
GAN_Track(c, arm, GAN_CH_ROT, tiempos, quats, nKeys);
GAN_ClipEnd();                  /* devuelve el id definitivo */

/* 3) reproducción: init/tick/shutdown por frame */
int s = GAN_Play(c, true, 1.0f);            /* loop, velocidad */
GAN_CrossFade(s, otroClip, 0.25f, true, 1); /* fundido en 0.25 s */
GAN_Tick(dt);                               /* UNA llamada por frame */
const GANTransform* w = GAN_GetWorld(arm);  /* pose compuesta O(1) */

/* 4) o directamente desde el disco: .vrm / .vrma / .glb */
GANLoadResult r;
GAN_LoadGLB("personaje.vrm", &r);   /* huesos + rest + clips */
int clip = GAN_ClipId("saludo");    /* r.clipNames[i] lista lo cargado */

/* 5) LOD de esqueleto (parametrizable, no todo-o-nada) */
GAN_SetQuality(GAN_Q_NO_FINGERS);  /* congela dedos */
GAN_SetQuality(GAN_Q_CORE);        /* congela todo lo no-humanoid */
```

## Parametrización

- Presupuestos en Init: `maxBones` (0=64), `maxClips` (0=16),
  `maxSamplers` (0=4, recomendado 2 para cross-fade), `clipArenaKB`
  (0=256 KB de keyframes). Desborde = `GAN_ERR_FULL`, nunca crece.
- Calidad global: `GAN_Q_FULL` / `GAN_Q_NO_FINGERS` / `GAN_Q_CORE` — los
  huesos excluidos se CONGELAN en su última pose (LOD de la era: no
  desaparecen, dejan de costar).
- `speed` por sampler, `loop` por sampler, `GAN_SetTime` para scrubbing.

## Contratos verificados (oráculo 158/158 + lector 26/26, demo 8/8)

- Tick de 30 huesos × 2 samplers × 30 pistas de 120 keys = **0.004 ms**
  (contrato ≤ 0.05 ms, margen >10x). ASAN+UBSAN limpio en ambas suites.
- Lector GLB: errores honestos (fichero ausente = NOT_FOUND, magic
  corrupto = ARG); con animaciones solo definen huesos animados + ancestros
  (un .VRM real arrastra cientos de nodos de malla, el presupuesto manda).
- nlerp SOLO para mezclar samplers (caminos < 1 rad, barato); slerp para
  muestrear keyframes (precisión en toda la pista). Decisión en ENGINE.md.
- Arena sin retroceso: un track que no cabe falla limpio y no consume.
- Los no-loop mueren DESPUÉS de dejar puesta su pose final.

## Dependencias

NINGUNA (C99 puro, -lm). Otros módulos pueden consumir `GAN_GetWorld` por
API pública (hooks alimenta sus anclas con la transformada del hueso).

## Uso

    make test    # oráculo
    make demo    # 7 fases sin ventana
    make asan    # oráculo con ASAN+UBSAN

## Verificación opcional contra raylib real

El núcleo es headless; contra raylib de verdad (setup rlsw del cuartel,
requiere ventana: Xvfb :99), opcional:

```
make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
```

Prueba: la pose mundial compuesta por `GAN_Tick` (raíz + hijo con offset
local) pintada en una ventana real cae a píxel exacto donde el esqueleto
dice — el puente pose->render, no solo los números.

## API pública completa

El flujo principal (Init → DefineBone → ClipBegin/Track/ClipEnd → Play →
Tick → GetLocal/GetWorld) está en "En 10 líneas". Resto de la superficie
(referencia canónica: `src/ganim.h`):

| Símbolo | Papel |
| --- | --- |
| `GAN_BoneId` / `GAN_BoneParent` / `GAN_BoneCount` | introspección del esqueleto |
| `GAN_Quality` | LOD de esqueleto vigente (consulta del valor puesto con SetQuality) |
| `GAN_ClipDuration` | duración del clip |
| `GAN_Stop` | parada del sampler con fade |
| `GAN_SamplerActive` / `GAN_SamplerTime` | estado y tiempo del sampler |
| `GAN_QuatNlerp` / `GAN_QuatMul` / `GAN_QuatRotate` | matemática de quaternions pública del núcleo |
| `GAN_GetError` | último error (para ids -1) |

## Garantías (verificadas por el oráculo)

Esqueleto por huesos con rol humanoid canónico VRM; clips por canales
(T/R/S) con keyframes copiados a la arena (cero punteros externos);
muestreo con nlerp/lerp y clamp a extremos; cross-fade con pesos
normalizados entre 2 samplers; composición de pose mundial en UNA pasada
(padres primero); LOD de esqueleto parametrizable (completo / sin dedos /
solo núcleo). Lector .VRM/.VRMA con oráculo propio (26 checks). Cero malloc
tras Init. Coste: 30 huesos, 2 samplers x 30 pistas = 0.0039 ms
(contrato <= 0.05). ASAN+UBSAN limpio (U58).

## Límites honestos (v0.1)

nlerp, no slerp (la era pagaba nlerp; visualmente suficiente a 30-60 Hz
para ángulos pequeños). Cross-fade global (sin máscaras parciales por
hueso). Sin IK ni root motion: la pose es local; el desplazamiento del
personaje lo integra el juego. Solo humanoid VRM mapeado; esqueletos
personalizados = `GAN_H_NONE` con nombres propios. Detalles: docs/ENGINE.md.

## Visor del soldier aligerado (v0.2, con gassets — demo visual de madurez)

`../../examples/ganim/demo_ganim_soldier.c` (raylib 6): un soldier humanoid de 21 huesos
cuyo esqueleto y 3 clips (idle / caminar / saludo) viven en un .vrm del
disco; gassets lo vigila (GA_HOST por mtime) y el visor lo RECARGA EN
VIVO cuando cambia (tecla R). Render "aligerado": cápsula por hueso con
la pose mundial de `GAN_GetWorld` — sin skinning, O(huesos), ~2k
triángulos. Cross-fade con 1/2/3, LOD de esqueleto con Q.

    make visor RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src   # compila + corre --auto
    ./build/demo_ganim_soldier          # interactivo (teclas en pantalla)
    ./build/demo_ganim_soldier --auto   # 7 fases + captura + EXIT

- **Corre solo en el sandbox** (Xvfb + raylib software RLSW): 7/7 fases
  EXIT 0 (79 fps sin cap, renderer 100% software). Paquete de evidencia
  committeado (protocolo de madurez): `../../examples/ganim/capture_final.png` +
  `../../test/ganim/pixel_oracle.py` (stdlib pura, lee la captura y falla si es
  negra o no muestra el esqueleto) + `../../test/ganim/last_run.log`
  (oráculos + ASan + corrida del visor + PIXEL_ORACLE_OK).

    # reproducir la captura committeada:
    make visor RAYLIB_HOME=<raylib-src>     # corre --auto, deja build/visor_soldier.png
    cp build/visor_soldier.png ../../examples/ganim/capture_final.png
    python3 ../../test/ganim/pixel_oracle.py ../../examples/ganim/capture_final.png   # PIXEL_ORACLE_OK
- **Presupuesto medido**: 76 fps sin cap en renderer 100% software
  (1280x720, ~2k tris); Tick de ganim 0.0002 ms; GL 3.3 con GPU sobra.
- **Oráculo headless propio** (52 checks, en `make test`): generador del
  fixture + lector + pipeline gassets completo (v1→v2, drain, recarga en
  vivo, touch sin churn, coste) — el camino disco→gassets→ganim→pose sin
  ventana. Detalles y referencias: `docs/ENGINE.md` §8.

## F0 — skinning CPU, capas, IK 2-bone y eventos (v0.2.0, OMEGA)

El pase F0 (testamento v1.0, puertas 1-2 en `docs/DESIGN-F0.md`) añade,
de forma ADITIVA sobre la API v0.1.1, las cuatro features del hueco del
roadmap §1.1. Orden del Tick: samplers → **capas** (mask64, orden
layerId ASC) → compose mundo → **IK** (ikId ASC, re-compone) → cola de
**eventos** lista para consumir.

```c
/* skinning CPU: la paleta es el ÚNICO acoplamiento con el renderer */
float pal[64 * 16];
int n = GAN_SkinPalette(pal, 64);   /* mat4 column-major T·R·S, m[15]=1 */

/* capa de puño sobre la pose base: solo el antebrazo (bit 9) */
int lay = GAN_LayerAdd(GAN_ClipId("puño"), true, 1.0f, 1u << 9, 0.75f);
GAN_LayerPeso(lay, 0.25f);          /* en vivo, clamp 0..1 */

/* IK analítico: efector al target, el pole decide el lado del codo */
float tgt[3] = {0.6f, 0.8f, 0.0f}, pole[3] = {0, 0, 1};
int ik = GAN_IKAdd(upperArm, lowerArm, tgt, pole);
GAN_IKTarget(ik, 0.4f, 0.9f, 0.1f); /* en espacio MUNDO de la raíz */

/* eventos declarados EN el clip; el juego los consume tras el Tick */
GAN_EventAdd(GAN_ClipId("andar"), 0.30f, EV_PIE_IZQ);  /* pisada -> sonido */
GAN_Tick(dt);
for (int i = 0; i < GAN_EventCount(); i++) { GANEvent e; GAN_EventAt(i, &e); }
```

**Presupuesto medido (2026-12-18, método de la casa: bucle cerrado,
2000 muestras, gcc -O2, GT_Budget límite duro en el oráculo):**

| Operación | Medido | Contrato (DISENO-F0 §5) |
| --- | --- | --- |
| Tick + capa + IK + paleta, 21 huesos | **0.0028 ms** | ≤ 0.10 ms |
| Paleta sola, 21 matrices | **0.00008 ms** | ≤ 0.02 ms |

**Verificación (puerta 4):** oráculo F0 `../../test/ganim/test_ganim_f0.c`
(gtest de la casa) 80/0: paleta analítica exacta (T·R·S column-major),
capa con máscara (hueso NO enmascarado INTACTO bit a bit, peso en vivo,
lápida de ids), IK con triángulo exacto L1=L2=1 (efector CAE en el
target a 1e-4; codo en (0.3, 0.4, ±0.866) según el pole; fuera de
alcance = apunta al target con clamp L1+L2), eventos en orden (t, id)
con wrap de loop y cola fija (`maxEvents`, 0=32), determinismo ×2
(paleta byte a byte), goldens `../../test/ganim/golden/f0_palette_v1.bin` y
`f0_fuzz_state_v1.bin`, fuzz 20k con réplica EXACTA del compose del
núcleo verificada bit a bit por iteración, presupuesto con límite
duro. BUG de puerta 4 con regresión: `GAN_ClipBegin` hacía memset y
borraba la cola de eventos preasignada (`GAN_EventAdd` → ERR_FULL).
`make test` = suite v0.1 (175 + 26 + 52) + F0 (80) en verde;
`make f0demo` = demo headless 6/6 fases (H2 ×2 incluido); `make asan`
cubre los 4 binarios + demo, ASan+UBSan limpio.

**Contratos F0 (detalle en docs/DESIGN-F0.md):** capas aplicadas en
orden de layerId ASC, cada una mezcla SOLO los canales que su clip
pista sobre el resultado de la anterior (con una capa es exactamente
`lerp(localBase, localCapa, peso)`); peso 0 = capa inerte sin coste de
mezcla; remove = lápida (id estable, el pool reutiliza solo al llenar).
IK: longitudes REPOSO (hijo del lower como efector; hoja = segmento
simétrico, eje Y-up), escala ignorada, sin iteraciones (solución
cerrada, determinista); fuera de alcance el hueso APUNTA al target.
Eventos: ventana `[tAnterior, tActual)` con wrap (un Tick no salta más
de un ciclo), desbordamiento de la cola fija descartado, la cola se
limpia sola al iniciar el siguiente Tick (consume de la casa).

## Captura de pose para ragdoll

```c
GANTransform local[64], world[64]; /* con maxBones <= 64 */
uint32_t n = GAN_PoseCapture(local, world, GAN_BoneCount());
GAN_PoseRestore(local, GAN_BoneCount()); /* recompone padres→hijos */
```

Captura local/mundo en buffers del caller para crear el ragdoll desde la
pose exacta de muerte; no altera rest/samplers/capas/IK. Verificación:
`../../test/ganim/test_pose.c` (28 checks) incluida en `make test` y `make asan`.

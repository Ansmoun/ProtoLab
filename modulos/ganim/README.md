# ganim — módulo 2: Animaciones .VRM/.VRMA: esqueleto + lector (BRAVO)

Esqueleto humanoid (tabla de 25 roles VRM como schema), clips de canales
(pos/rot/scale con keyframes en una arena de presupuesto fijo) y samplers
con cross-fade. Un `GAN_Tick(dt)` por frame: muestrea, mezcla con pesos y
compone padres→hijos en UNA pasada. C99 puro, cero malloc tras `GAN_Init`.

**Alcance v0.1.1:** núcleo de animación + lector .VRM/.VRMA (contenedor
GLB de glTF 2.0: huesos humanoid por nombre, rest desde el TRS del nodo,
animaciones → clips). Fuera de alcance honesto: skinning de vértices,
morph targets, IK, blend trees (documentado en docs/MOTOR.md §6).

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
  muestrear keyframes (precisión en toda la pista). Decisión en MOTOR.md.
- Arena sin retroceso: un track que no cabe falla limpio y no consume.
- Los no-loop mueren DESPUÉS de dejar puesta su pose final.

## Dependencias

NINGUNA (C99 puro, -lm). Otros módulos pueden consumir `GAN_GetWorld` por
API pública (ganchos alimenta sus anclas con la transformada del hueso).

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
personalizados = `GAN_H_NONE` con nombres propios. Detalles: docs/MOTOR.md.

## Visor del soldado aligerado (v0.2, con gassets — demo visual de madurez)

`demo/demo_ganim_solidado.c` (raylib 6): un soldado humanoid de 21 huesos
cuyo esqueleto y 3 clips (idle / caminar / saludo) viven en un .vrm del
disco; gassets lo vigila (GA_HOST por mtime) y el visor lo RECARGA EN
VIVO cuando cambia (tecla R). Render "aligerado": cápsula por hueso con
la pose mundial de `GAN_GetWorld` — sin skinning, O(huesos), ~2k
triángulos. Cross-fade con 1/2/3, LOD de esqueleto con Q.

    make visor RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src   # compila + corre --auto
    ./build/demo_ganim_solidado          # interactivo (teclas en pantalla)
    ./build/demo_ganim_solidado --auto   # 7 fases + captura + EXIT

- **Corre solo en el sandbox** (Xvfb + raylib software RLSW): 7/7 fases
  EXIT 0 (79 fps sin cap, renderer 100% software). Paquete de evidencia
  committeado (protocolo de madurez): `demo/captura_final.png` +
  `tests/pixel_oracle.py` (stdlib pura, lee la captura y falla si es
  negra o no muestra el esqueleto) + `tests/ultima_corrida.log`
  (oráculos + ASan + corrida del visor + PIXEL_ORACLE_OK).

    # reproducir la captura committeada:
    make visor RAYLIB_HOME=<raylib-src>     # corre --auto, deja build/visor_soldado.png
    cp build/visor_soldado.png demo/captura_final.png
    python3 tests/pixel_oracle.py demo/captura_final.png   # PIXEL_ORACLE_OK
- **Presupuesto medido**: 76 fps sin cap en renderer 100% software
  (1280x720, ~2k tris); Tick de ganim 0.0002 ms; GL 3.3 con GPU sobra.
- **Oráculo headless propio** (52 checks, en `make test`): generador del
  fixture + lector + pipeline gassets completo (v1→v2, drain, recarga en
  vivo, touch sin churn, coste) — el camino disco→gassets→ganim→pose sin
  ventana. Detalles y referencias: `docs/MOTOR.md` §8.

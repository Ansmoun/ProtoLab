# ganim — REFERENCIAS F0 (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta para el pase F0
(**skinning CPU matricial, blending por capas con pesos, IK simple,
eventos de animación** — hueco de roadmap §1.2: "Skinning real (CPU
matricial), blending por capas con pesos, IK simple, eventos de
animación"). La base documental vive en `docs/MOTOR.md`; este archivo lo
pone en formato de puerta 1. El cuartel no tiene ficha propia de ganim:
las referencias son de los módulos emparentados.

## Fuentes estudiadas

| Fuente | Qué miraba | Qué adopta ganim |
|---|---|---|
| `godot/` (AnimationTree: blending por capas con máscaras de huesos, pesos en vivo) | cómo se componen capas sobre una pose base | ADOPTA: capa = sampler + MÁSCARA de huesos (bit i = hueso i) + peso; la capa mezcla su pose SOLO en los huesos enmascarados, con `lerp(poseBase, poseCapa, peso)` — los pesos cambian EN VIVO sin reiniciar samplers. La máscara es datos, no código. |
| `godot/` (SkeletonIK, dos huesos analítico) | IK simple de la era | ADOPTA 2-bone analítico (ley de cosenos) con pole-hint: cero iteraciones, cero convergencia, determinista por construcción. Se aplica DESPUÉS del muestreo y ANTES de componer el mundo. |
| `defold/` (runtime de animación por eventos de keyframe) | cómo se disparan eventos sin reloj de pared | ADOPTA: eventos declarados EN el clip (t + id de usuario); el Tick los emite en ORDEN (t, id) para la ventana [tAnterior, tActual), a una COLA consultable — sin callbacks reentrantes, el juego consume cuando quiere. |
| `irrlicht/` + `representa3d/` (paleta de matrices de skinning) | qué entrega el animador al renderer | ADOPTA: paleta de mat4 por hueso EN ORDEN DE HUESO (`GAN_SkinPalette`), compuesta en UNA pasada padre→hijo; el renderer (CPU o GPU) solo la consume. Formato column-major del motor, matriz float[16]. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | El Tick es función pura de (dt inyectado, comandos): mismos comandos = misma paleta byte a byte (golden). Los eventos salen en orden determinista, jamás por reloj. |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo gtest con números exactos (pesos, ángulos IK, eventos), golden de paleta, fuzz con modelo espejo, presupuesto GT_Budget duro (franja §5: skinning CPU ≤ 2.00 ms / 64 humanoides × 21 huesos). |

## Qué se adopta (resumen del pase F0)

1. **Paleta de skinning CPU matricial**: `GAN_GetMatrix` (un hueso) +
   `GAN_SkinPalette` (toda la paleta, orden de hueso, float[16] por
   hueso) — el puente profesional hacia el renderer.
2. **Blending por capas**: máscara de huesos + peso en vivo (Godot
   AnimationTree); hasta `maxLayers` capas sobre la base del cross-fade
   v0.1 (API intacta).
3. **IK 2-bone analítico** con pole-hint por par (codo/rodilla): se
   resuelve en el Tick, antes de componer el mundo.
4. **Pose capturable para ragdoll (concepto fast-fps, MIT)**: el
   ragdoll nace de la pose exacta de muerte, no de una pose genérica.
   `GAN_PoseCapture` entrega local/mundo como datos; la física secundaria
   queda fuera de ganim. Se adopta el contrato, no el código Rust.
5. **Eventos por clip**: cola determinista del Tick, consumible por el
   juego (`GAN_EventCount/At`), sin callbacks reentrantes.

## Qué se descarta y por qué

- **IK iterativo (CCD/FABRIK)**: converge con reloj/iteraciones variables
  y rompe determinismo barato; el 2-bone analítico cubre brazos/piernas
  de la era y es exacto.
- **Skinning en GPU como responsabilidad del módulo**: ganim entrega la
  paleta (dato); subir/uploadea el renderer. El módulo sigue siendo C99
  puro sin raylib.
- **Animación procedural/blendspaces 2D** (Godot): fuera del hueco §1.2;
  las capas con pesos ya cubren walk+aim de la era.
- **Callbacks de eventos**: reentrancia dentro del Tick = orden no
  controlado; cola consultable en su lugar.

## Licencias

Núcleo C99 propio. Fichas: lectura-concepto (Godot MIT, Defold CC-BY,
Irrlicht zlib, concepto-con-cita de rutas).

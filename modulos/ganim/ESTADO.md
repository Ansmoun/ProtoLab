# ESTADO.md — ganim (módulo 2, BRAVO)

## Versión: v0.2.0 — pase F0 de OMEGA (unidad 2026-12-18T01:30:58Z)

### Unidad F0 en curso — puertas 1-7 de ganim, falta puerta 8 (auditoría)

Estado tras la unidad de OMEGA (2026-12-18):

- **Puertas 1-2** (commit df02948, sobrevivió al apagón): REFERENCIAS-F0
  + DISENO-F0 ANTES de código.
- **Puertas 3-4** (commits de esta unidad): API v0.2.0 aditiva —
  skinning CPU (`GAN_GetMatrix`/`GAN_SkinPalette`, mat4 column-major
  T·R·S, m[15]=1), capas con máscara 64 huesos en orden layerId ASC
  (`GAN_LayerAdd/Peso/Remove/Active/Count`), IK 2-bone analítico con
  longitudes de reposo y pole por doble candidato determinista
  (`GAN_IKAdd/Target/Peso/Remove/Active`), eventos en cola fija con
  ventana [tPrev,tNew), wrap de loop y orden global (t,id)
  (`GAN_EventAdd/EventCount/EventAt/EventsClear`).
  BUG de puerta 4: `GAN_ClipBegin` hacía memset y borraba
  events/evCap preasignados → `GAN_EventAdd` devolvía ERR_FULL; fix
  conservando los buffers (regresión en el oráculo F0).
- **Puerta 4 (verificación)**: oráculo F0 `../../test/ganim/test_ganim_f0.c` 80/0
  sobre gtest (paleta analítica exacta; capa con máscara: hueso libre
  INTACTO bit a bit; IK triángulo L1=L2=1 con efector en el target y
  codo (0.3,0.4,±0.866) según pole; eventos orden (t,id) + wrap + cola
  fija; determinismo ×2; goldens f0_paleta_v1.bin y f0_fuzz_estado_v1.bin;
  fuzz 20k con réplica EXACTA del compose bit a bit por iteración).
  Suite v0.1 intacta: 175 + 26 + 52.
- **Puerta 5 (rendimiento)**: presupuesto medido 2026-12-18 (GT_Budget,
  gcc -O2, 2000 muestras): Tick+capa+IK+paleta de 21 huesos = 0.0028 ms
  ≤ 0.10 (contrato propio); paleta sola = 0.00008 ms ≤ 0.02. Límite
  duro en el oráculo.
- **Puerta 6 (docs)**: README con sección F0 (ejemplo que compila,
  presupuestos con fecha, contratos), goldens y Makefile (test/asan
  cubren el oráculo F0; `make f0demo`).
- **Puerta 7 (demo + evidencia)**: `../../examples/ganim/demo_ganim_f0.c` headless 6/6
  fases DEMO_OK (paleta, capas, IK en arco, eventos con wrap,
  determinismo H2 ×2, coste); `../../test/ganim/ultima_corrida.log` con test +
  demo + asan (4 binarios ASan+UBSan limpios). Nota: demo headless por
  el sandbox sin GLX (precedente ginput/ganchos); el visor visual v0.2
  con captura + pixel_oracle ya está commiteado de la unidad anterior.
- **Puerta 8**: PENDIENTE (auditoría entre pares, clone fresco).

**Pendiente de la misma unidad (registro): gassets F0** — handles con
referencia contada, bundles GAB1 serializables, Request/Fulfill/Cancel
sin hilos (docs/gassets/DISENO-F0.md ya commiteado). La puerta 4 de
gassets perdida en el apagón (oráculo 187/0 + fix del orden canónico
ASC en GA_BundleSerialize) se reconstruye de cero con esa lección.

## Versión: v0.1.1 — núcleo + lector .VRM/.VRMA, oráculo y demo en verde

### Unidades cerradas

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES de
programar. Moderno: la tabla humanoid de VRM como schema (25 roles),
clips de canales con keyframes y cross-fade de Unity/Unreal/Godot,
blend trees reducidos a 2 samplers con pesos. Época: esqueletos mínimos
con presupuestos fijos, interpolación lineal barata, LOD congelando
huesos en vez de ocultarlos, arenas de memoria sin malloc por frame.
Descartes documentados: parseo GLB/JSON en el núcleo, blend trees
genéricos, IK, física secundaria.

**U2 — núcleo + oráculo en verde.** `src/ganim.h` + `src/ganim_core.c`.
- Esqueleto: `GAN_DefineBone(nombre, padre, rol)` — duplicado y
  padre-no-declarado = error honesto; `GAN_SetRest` para el reposo.
- Clips: construcción `ClipBegin/Track/ClipEnd`; el clip se registra en
  Begin sin confirmar y `ClipEnd` devuelve el id definitivo (no se puede
  Track sobre un clip ya confirmado).
- Keyframes en arena de presupuesto fijo, sin retroceso: un track que no
  cabe falla limpio y no consume.
- Samplers: Play/Stop/CrossFade/SetTime; saliente muere al terminar su
  fade (lápida, ids estables); el no-loop muere DESPUÉS de muestrear su
  pose final.
- Mezcla: nlerp entre samplers; slerp para muestrear keyframes (el
  nlerp en pistas largas sub-gira: 0.097 rad donde debía 0.1 — cazado
  por el oráculo).
- LOD por calidad: FULL / NO_FINGERS / CORE; los excluidos se congelan
  en su última pose.
- Composición mundial padres→hijos en UNA pasada (orden de declaración).
- Bugs cazados por el oráculo durante la construcción: (1) ClipBegin no
  registraba el clip en construcción; (2) double-free del buffer de
  tracks al reusar slot de clip; (3) no-loop moría antes de dejar su
  pose final; (4) el fade de entrada anulaba el peso al completarse
  (weight = 1-k con fadeDir ya a 0); (5) sub-giro de nlerp en keyframes.
- Oráculo: **158/158** (`make test`). ASAN+UBSAN limpio (`make asan`).
- Coste medido: Tick de 30 huesos × 2 samplers × 30 pistas de 120 keys
  = **0.004 ms** (contrato ≤ 0.05 ms, margen >10x).

**U3 — demo + docs.** `../../examples/ganim/demo_ganim.c`: **7/7 fases** (esqueleto
humanoid declarado con tabla, saludo muestreado exacto, loop idéntico
en t y t+dur, cross-fade sin salto que converge, LOD congelando dedos y
accesorios, composición pecho→mano con distancia conservada, coste).
Makefile, README con API y contratos, ESTADO.

**U4 — lector .VRM/.VRMA (v0.1.1).** `src/ganim_glb.c` + `src/ganim_glb.h`
+ `../../test/ganim/test_ganim_glb.c` + fase 8 de la demo.
- El contenedor: GLB de glTF 2.0 (magic + chunk JSON + chunk BIN); un
  .VRMA es lo mismo con una animación dentro.
- Nodes con nombre → huesos (24 roles humanoid de VRM mapeados);
  TRS del nodo (o descomposición de matrix) → rest por GAN_SetRest.
- Animaciones → clips: canales rotation/translation/scale con keyframes
  copiados UNA vez a la arena; duración desde el último input; nombre
  del animation (o animN si no lleva); duplicados se saltan.
- Regla de presupuesto: con animaciones solo se definen los huesos
  animados + ancestros (un .VRM real arrastra cientos de nodos de
  malla); sin animaciones, todos los nodos nombrados (esqueleto estático).
- JSON parser mínimo propio (DOM desechable, malloc solo durante la
  carga; el runtime sigue sin asignar por frame). Acceso directo al
  chunk BIN: sin copiar de más; soporta byteStride, byteOffset y
  accessors normalizados (UBYTE/USHORT/UINT/FLOAT).
- Bugs cazados por el oráculo del lector: (1) buffer de valores VEC3
  con stride 4 que el núcleo leía empaquetado a 3 — la cadera del
  fichero salía con basura; (2) comprobaciones de rest antes del primer
  Tick (la pose local nace en el Tick, lección del oráculo del núcleo).
- Errores honestos: fichero ausente = GAN_ERR_NOT_FOUND; magic/malloc
  corruptos = GAN_ERR_ARG; nada queda definido si la carga falla.
- Oráculo del lector: **26/26** (generador de GLB propio dentro del
  test: esqueleto, roles, parents, rest, duración, reproducción
  muestreada 45°/90°/final del no-loop, fichero truncado, fichero
  ausente, basura). ASAN+UBSAN limpio.
- Demo: **8/8 fases** (fase 8 nueva: escribe un .vrm al disco, el lector
  lo carga — 5 huesos humanoid + clip "saludo_vrm" — y lo reproduce).

### Verificación DOBLE (orden admin U57)

**PRIMERA (headless):** oráculo 158/158 (`make test`, -O2) + lector
26/26, demo 8/8 (`make demo`), ASAN+UBSAN limpio en ambas suites
(`make asan`). Coste: 0.004 ms por Tick (30 huesos, 2 samplers), dentro
del contrato ≤ 0.05 ms.

**SEGUNDA (re-lectura contra la doc):** API usada = API docada en
README.md (verificado función por función); presupuestos respetados
(maxBones/maxClips/maxSamplers/clipArenaKB con GAN_ERR_FULL, cero malloc
tras Init — el lector solo asigna durante la carga y lo libera todo);
dependencias: NINGUNA declarada y verificada (C99 + -lm). MOTOR.md
re-leído contra el código: tabla VRM como schema, nlerp/slerp con su
justificación, LOD por congelación, regla de huesos animados+ancestros
y límites honestos (sin skinning, sin morph targets, sin IK) están tal
como se documentaron. La regeneración del fixture GLB en cada pasada
del oráculo demuestra el camino completo disco→núcleo→pose.

### Siguiente paso

MÓDULO 2 CERRADO (núcleo + lector en verde). Siguiente de la lista
BRAVO: módulo 15 — Red/NetCode (8º), headless.

### Notas de relación con otros módulos

- ganchos (20): sus anclas se pueden alimentar con `GAN_GetWorld` del
  hueso — solo API pública, dependencia declarada allí.
- Configuración (17) / Guardado (13): la arena de clips es estado de
  construcción, no del jugador; no aplica persistencia directa.
- Red (15): las poses (`GAN_GetLocal` de todos los huesos) son el
  candidato natural a snapshot comprimido; decisión para entonces.

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 158/158 + lector .VRM/.VRMA 26/26. | Verificacion 2: demo 8/8 fases (30 huesos, 2 samplers x 30 pistas 0.0039 ms <= 0.05; .vrm del disco cargado y reproducido). Relectura API-vs-doc: 27/27 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno.
**U66 (2026-12-15 04:45 UTC)**: `make rlcheck` — validación OPCIONAL permanente contra raylib 6.2 real (rlsw + Xvfb del cuartel): pose compuesta (hips 160,150 + torso hijo 160,120) pintada en ventana real cae a píxel exacto. No forma parte del oráculo headless.

---

## v0.2.0 — VISOR DEL SOLDADO ALIGERADO (OMEGA, 2026-12-17; ganim+gassets)

**Qué**: la demo visual de madurez del par ganim+gassets (requisito del
registry). `../../examples/ganim/demo_ganim_solidado.c` + `../../examples/ganim/soldado_fixture.h`
(generador del .vrm compartido) + `../../test/ganim/test_ganim_solidado.c` (oráculo
headless del camino completo). El soldado (21 huesos VRM, 3 clips) vive
en `build/soldado.vrm`; gassets lo vigila y publica; el visor recarga en
vivo (Shutdown/Init/LoadGLB) y renderiza el esqueleto como cápsulas
(sin skinning — límite honesto §6 de MOTOR.md).

**Evidencia**:
- **Demo visual corre sola en el sandbox** (Xvfb + raylib 6.2 RLSW
  software): `--auto` = **7/7 fases, EXIT 0** — pipeline v1, pose viva,
  cross-fade sin salto (2 samplers a mitad, 1 al morir el saliente,
  max salto de pose 0.057), hot-reload en vivo (v2, recarga consumida,
  variante ×2 visible), rendimiento (76 fps sin cap, 281 frames), captura
  `build/visor_soldado.png` + **oráculo de píxeles** (fondo dominante,
  738 muestras de hueso, 0 negras; captura enderezada del quirk RLSW).
- **Oráculo headless del visor: 52/52** (determinismo del generador,
  lector GLB: 21 huesos/roles/duraciones/poses, pipeline gassets v1→v2
  con DrainReloads, touch sin churn, coste Tick <= 0.05 ms). Suite
  íntegra del módulo: **175 + 26 + 52, ASAN+UBSAN limpio**.
- **gassets tocado (v0.3.1)**: el stat POSIX del host ahora mide el mtime
  con NANOSEGUNDOS — dos escrituras en el mismo segundo ya se detectan
  (el visor regenera el fixture en vivo); suites de gassets intactas
  (42+25+43, goldens byte a byte, ASAN limpio).
- **Presupuesto** (README + MOTOR.md §8): 76 fps software; 0.0002 ms/Tick;
  ~2k triángulos. La prueba en HD 2000 real queda como verificación
  opcional del admin (el flujo ya no depende de ella).
- **Estado**: CANDIDATO en el registry (el COORD valida contra commits).

**Bugs cazados durante la construcción**:
- (1) El retorno de `GAN_CrossFade` es `GANResult` (0 = OK), NO un id de
  sampler: tratarlo como id ponía `vis.sampler = 0` (sampler muerto). El
  ancla del fade es el sampler de arranque; el nuevo id lo asigna el
  propio CrossFade internamente.
- (2) El clip `idle` no animaba manos/pies → el lector (animados +
  ancestros) dejaba el esqueleto a 14 huesos. Lección en MOTOR.md §8.
- (3) Buffers del generador desbordados silenciosamente al crecer el
  fixture (el jput suelta sin avisar): agrandados y el oráculo del
  generador (memcmp determinista) los cubre.

## Extensión pose para ragdoll

- `GAN_PoseCapture`/`GAN_PoseRestore`: captura local/mundo en buffers
  del caller y recomposición padres→hijos, sin alterar rest/IK/capas.
- Verificado: `../../test/ganim/test_pose.c` 28 checks + suite completa y ASan.

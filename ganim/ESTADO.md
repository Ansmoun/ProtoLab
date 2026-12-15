# ESTADO.md — ganim (módulo 2, BRAVO)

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

**U3 — demo + docs.** `demo/demo_ganim.c`: **7/7 fases** (esqueleto
humanoid declarado con tabla, saludo muestreado exacto, loop idéntico
en t y t+dur, cross-fade sin salto que converge, LOD congelando dedos y
accesorios, composición pecho→mano con distancia conservada, coste).
Makefile, README con API y contratos, ESTADO.

**U4 — lector .VRM/.VRMA (v0.1.1).** `src/ganim_glb.c` + `src/ganim_glb.h`
+ `tests/test_ganim_glb.c` + fase 8 de la demo.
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

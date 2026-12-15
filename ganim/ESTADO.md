# ESTADO.md — ganim (módulo 2, BRAVO)

## Versión: v0.1.0 — núcleo de animación completo, oráculo y demo en verde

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

### Verificación DOBLE (orden admin U57)

**PRIMERA (headless):** oráculo 158/158 (`make test`, -O2), demo 7/7
(`make demo`), ASAN+UBSAN limpio (`make asan`). Coste: 0.004 ms por Tick
(30 huesos, 2 samplers), dentro del contrato ≤ 0.05 ms.

**SEGUNDA (re-lectura contra la doc):** API usada = API docada en
README.md (verificado función por función); presupuestos respetados
(maxBones/maxClips/maxSamplers/clipArenaKB con GAN_ERR_FULL, cero malloc
tras Init); dependencias: NINGUNA declarada y verificada (C99 + -lm).
MOTOR.md re-leído contra el código: tabla VRM como schema, nlerp/slerp
con su justificación, LOD por congelación y límite honesto (sin lector
GLB/JSON) están tal como se documentaron. Límite: la lectura de
ficheros .VRM/.VRMA no existe aún (siguiente unidad natural); el
oráculo demuestra el núcleo vía API, que es lo que un cargador llamaría.

### Siguiente paso

Unidad siguiente dentro de ganim: lector .VRM/.VRMA (contenedor GLB +
JSON → huesos, rest y clips por API pública). Tras cerrarla con su
madurez, módulo 15 — Red/NetCode (8º de la lista BRAVO), headless.

### Notas de relación con otros módulos

- ganchos (20): sus anclas se pueden alimentar con `GAN_GetWorld` del
  hueso — solo API pública, dependencia declarada allí.
- Configuración (17) / Guardado (13): la arena de clips es estado de
  construcción, no del jugador; no aplica persistencia directa.
- Red (15): las poses (`GAN_GetLocal` de todos los huesos) son el
  candidato natural a snapshot comprimido; decisión para entonces.

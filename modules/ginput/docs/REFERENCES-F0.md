# REFERENCIAS-F0 — ginput v0.3.0 (gamepad avanzado · vibración · combos · consumo)

Unidad F0 del testamento (roadmap §3, puertas 1-2 ANTES de código).
Hueco declarado en roadmap §1.1 para ginput: *«Gamepad avanzado,
vibración, combos, consumo de input (quién lo roba)»*.

Fichas del cuartel estudiadas COMPLETAS para esta unidad
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`):
`godot/bravo-G6-input.md`, `defold/bravo-D5-input.md`,
`phaser/bravo-PH5-input.md`, `xash3d/bravo-X16-input.md`.
El diseño previo del módulo (docs/ENGINE.md, v0.1) ya fusionaba
SDL2/Unity/Godot/Steam Input × SNES/arcade; esta unidad añade las
cuatro features que faltaban del catálogo, cada una con su fuente.

## Qué se tomó de dónde (puerta 1)

### 1. Consumo de input — «quién roba la acción»

- **Defold D5** (`comp_script.cpp`, ficha D5 §2): el componente devuelve
  `INPUT_RESULT_CONSUMED` y la propagación se CORTA; el consumo es
  explícito y el orden de componentes decide la prioridad. → Adoptado:
  `GI_Consume()` marca la acción como consumida POR EL RESTO DEL FRAME;
  las consultas del juego (Down/Pressed/Released/Value) pasan a "no"
  sin que el juego lo sepa salvo que pregunte `GI_Consumed()`.
- **Phaser PH5** (`InputManager.js:370-391, 525-547`): captura por pila
  (la primera escena que consume bloquea a las inferiores), `topOnly`.
  → Adoptado el CONCEPTO de prioridad por orden: en ProtoLab no hay
  pila de escenas, así que la prioridad es el ORDEN DE LLAMADA dentro
  del frame (la UI consume antes; el orden es determinista y del juego).
- **Xash3D X16** (`in_keys.c:738-769`): cliente-consume-primero con
  estado dual (down/gamedown) para distinguir presión global vs
  en-juego. → Adoptado el principio "quien está más arriba en la capa
  de juego decide primero"; el descarte del estado dual va abajo.

### 2. Auto-repeat (gamepad avanzado)

- **Xash3D X16** (`in_keys.c:794-798`): auto-repeat selectivo con
  contador por tecla y permiso por destino. → Adoptado: repeat POR
  ACCIÓN con `delay` y `rate` EN TICKS DE FRAME (cero reloj de pared;
  determinista para el netcode). `GI_Repeated()` es un borde más, igual
  de limpio que Pressed/Released.
- **Defold D5** (`input.h`): `InputAction` con flag `m_Repeated` de un
  bit, entregado en la MISMA mónada que pressed/released. → Adoptado:
  repeat vive en el snapshot congelado, no en un callback.

### 3. Combos (arcade de la era)

- **Phaser PH5** (`InputPlugin.js:758-766`): `pollRate` como
  presupuesto de re-poll. → Adoptado como IDEA de presupuesto acotado:
  los combos viven en un POOL FIJO (maxCombos en GIConfig, defecto 16,
  secuencia ≤ 8 pasos), pasarse es `GIN_ERR_FULL`, cero alloc en frame.
- **La era (Street Fighter II, ventanas de Chain)**: la cadena se
  valida con una VENTANA DE TIEMPO desde el primer golpe. → Adoptado:
  ventana en TICKS (`ventanaTicks`), expiración determinista, re-arme
  automático tras disparar, reinicio si se pulsa el primer paso.
  Sin timers de pared: el buffer avanza por `GI_Update`.

### 4. Vibración (cola de comandos, agnóstica de dispositivo)

- **Defold D5** (packet HID por dispositivo, ficha §1): el dispositivo
  entrega packets y la capa de bindings los traduce; el motor nunca
  habla con el hardware directamente. → Adoptado INVERTIDO: el núcleo
  NO vibra; ENCOLA comandos `GI_Rumble(fuente, ms, fuerte, debil)` en
  una cola FIFO fija y el ADAPTADOR (raylib/plataforma) los drena con
  `GI_RumblePop()`. El núcleo sigue sin conocer hardware (contrato
  v0.1: «los adaptadores entregan señales» — ahora también reciben
  órdenes de salida, misma frontera).
- **SDL2 haptics** (descartado ya en v0.1, se mantiene): sin base de
  datos de dispositivos ni efecto de OS; el comando son 3 números.

## Qué se descartó y por qué (esta unidad)

- **Estado dual down/gamedown de Xash3D**: en ProtoLab el consumo
  (feature 1) resuelve lo mismo con menos estado; dos fuentes de
  verdad de "down" es la red flag que Defold D5 §4 señala.
- **Dead zone RADIAL para pares de sticks** (SDL gamepad advanced):
  exigiría re-procesar pares de ejes en la acción (la dz actual es por
  eje de fuente, escalada, verificada con números exactos). Queda para
  una unidad futura si un juego lo pide; documentado como límite.
- **Detección de gestos/tap-hold** (Unity interactions, PH5): sigue
  siendo lógica de juego sobre los bordes; la casa la pone en
  gscript/gevent, no en el driver de señales (descarte de v0.1
  re-confirmado).
- **Cola de rumble por fuente con pool por fuente**: memoria × fuentes
  para un caso de uso de 32 comandos; UNA cola global con tag de
  fuente y drenaje selectivo es suficiente y determinista.
- **Repeat basado en tiempo de pared** (Xash usa reloj real): prohibido
  por el contrato de la casa (roadmap §4.2.2: cero reloj en lógica).
  Ticks de frame inyectados, siempre.

## Prácticas del oficio que sostienen la unidad

- "Un solo snapshot por frame" (v0.1, espejo SNES): las 4 features
  nuevas viven DENTRO del snapshot; ninguna añade lecturas de hardware
  ni estado fuera del frame.
- "Si no está contado, no está presupuestado" (B4 bgfx, vía gevent
  F0): repeat/combos/rumble se evalúan en `GI_Update` y su coste entra
  en el presupuesto medido de la puerta 5.

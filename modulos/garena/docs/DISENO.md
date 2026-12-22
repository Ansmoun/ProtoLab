# garena — DISEÑO U-14

## Propósito y restricciones

`garena` genera entidades y una arena jugable sin assets externos. Es C99,
determinista y de capacidad fija: el host es dueño de `GAWorld` y `GAMap`; no hay
`malloc`, hilos, relojes ni backend gráfico en el núcleo. Usa únicamente la
API pública de `gmath`. No modifica `procedural`, `ganim`, `gworld`,
`representa3d` ni el prototipo FPS congelado; sus APIs se consumen como
integración externa cuando estén disponibles.

## Entidades y formas

- IDs `gen<<16 | (index+1)`; al destruir se invalida el ID y al reutilizar el
  slot cambia la generación. Hay 32 entidades, 16 partes por entidad y 12
  tracks por entidad.
- Formas: esfera (scale = radios), caja (scale = semiextensiones) y cápsula
  (scale = radio X/Z y semi-altura Y). Cada parte tiene posición, rotación,
  escala, color RGBA `0xRRGGBBAA`, rol y flag enabled.
- `GA_SpawnShape` crea una entidad con una parte genérica. `GA_SpawnWeapon`
  crea receiver, cañón, culata, empuñadura, cargador y miras según el tipo;
  el cuchillo tiene hoja y mango, no un bloque único.
- `GA_SpawnHumanoid` crea un maniquí de 11 partes: caderas, spine, cabeza,
  brazos, antebrazos, piernas y pies. Si `mesh_id != 0`, la entidad guarda el
  mesh externo y no genera partes; `GA_SetMesh(id, 0)` reconstruye el
  maniquí/procedural original. El fallback no depende de VRM ni de `ganim`.
- `GA_Attach` establece un padre válido y sin ciclos. `GA_AttachWeapon`
  adjunta el arma a la raíz del humanoide en la posición de la mano derecha;
  el host puede recolocarla con `GA_SetTransform`. `GA_GetWorldMatrix` y
  `GA_GetPartMatrix` componen TRS con matrices de `gmath`.

## Animación genérica

Un clip contiene tracks con `part=-1` (raíz) o un índice de parte, propiedad
POSICIÓN/ROTACIÓN/ESCALA y 1..8 keys ordenadas. Se copian los datos al entrar
en la entidad. POSICIÓN y ESCALA interpolan vec3; ROTACIÓN usa slerp y
normalización. `GA_Tick` acepta dt finito no negativo, avanza con loop por
`fmod` y en clips finitos hace clamp al final. `GA_SeekAnimation` evalúa de
inmediato. Cualquier parte genérica puede animarse; no hace falta un
esqueleto humanoide.

`GA_PlayHumanoidAnim` genera clips(IDLE/WALK/ATTACK) sobre los roles del
maniquí: balanceo de brazos/piernas, bob de caderas y ataque del brazo
derecho. Si se vinculó un mesh externo, solo están disponibles tracks de
raíz; el skinning externo debe usar la API pública de `ganim` por el dueño.

## Arena

`GA_MapArena` genera un mapa de 72×72 m con dos sites, carriles laterales,
muro central con pasos, plataforma elevada, rampas de acceso, escaleras de
0.25 m por peldaño, cajas de cobertura, columnas y spawns. No copia geometría
ni assets de CS 1.6: adopta sus principios de lectura (dos sites, rutas
largas/cortas, cobertura y elevación).

- `GABox`: centro y semiextensiones; `GARamp`: rectángulo con altura
  interpolada a lo largo de X o Z.
- `GA_MapHeight` devuelve la mayor superficie superior entre cajas y rampas
  en una coordenada XZ; el suelo tiene y=0. Sirve para spawns, demo y
  colisiones simples del host.
- Límites: 256 cajas, 32 rampas. `GA_MapAddBox`/`GA_MapAddRamp` validan
  semiextensiones, dimensiones y alturas finitas.

## Demo y verificación

El demo headless ejecuta spawns, fallback de malla, attach, clips
genéricos/humanoides, armas y mapa. El demo visual software dibuja la arena
y una galería de maniquí/arma en PNG stored, con doble render H2 y oráculo
de píxeles. Tests gtest: formas, generaciones, fallback, attach, animación
genérica y humanoide, mapa/alturas, límites, fuzz ≥10k, golden y ASan.

# gstream — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta para el pase F0
(**priorización por distancia, presupuesto de IO, precarga predictiva** —
hueco de roadmap §1.1). Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`). La base documental original
vive en `docs/ENGINE.md` (porqués de secciones/frustum/LOD/histéresis); este
archivo la pone en el formato de la puerta 1.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gstream |
|---|---|---|
| `gstream/alfa-AB-gstream.md` (A/B contra Quake BSP/PVS, ref alfa-T3) | qué le falta al director propio | VEREDICTO CONSERVAR + ABSORBER 1 (PVS-por-sección): queda DECLARADO para v2 — el F0 no toca visibilidad; se mantiene frustum por tick. Del A/B sale también la asimetría clave: el BSP precarga TODO y nosotros presupuestamos — por eso el presupuesto de IO es la pieza central del pase. |
| `gstream/alfa-AB-gstream.md` RELECTURA F2 (bgfx B4: `getAvailTransient*`) | consulta de presupuesto ANTES de emitir | ADOPTA 1:1 — el módulo expondrá cuánto presupuesto de IO queda EN el tick (`GST_IoLeft`): el consumidor pregunta antes de pedir carga, como bgfx antes de emitir geometría. |
| `godot/` (World Partition: celdas con prioridad por distancia al espectador) | orden de carga de celdas | ADOPTA: la cola NO es FIFO — cada tick se reordena por distancia a la cámara (lo cercano entra primero). Godot prioriza celdas cercanas al viewer; aquí además se separa en DOS CLASES: banda real (≤ loadDist) antes que precarga, para que la predictiva jamás deje sin presupuesto a la real. |
| `idtech/` + `doom3/` (mundo compilado, todo residente) | contraste de presupuesto | DESCARTA el modelo "todo en RAM": la casa exige presupuesto por tick medible; en cambio se conserva su lección de orden estable (desempate por índice de sección — determinismo de listas, contrato con gnet). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | La prioridad se calcula SOLO con estado determinista: distancia y velocidad de cámara INYECTADA (delta de posición entre ticks), jamás reloj de pared. Misma cámara = misma cola = mismas cargas (golden). |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo gtest con checks exactos (prioridad, anti-hambre, sesgo con números), golden byte a byte de listas, fuzz con modelo espejo, presupuesto GT_Budget duro. |

## Qué se adopta (resumen del pase F0)

1. **Prioridad por distancia** (Godot World Partition): reordenado por tick,
   dos clases (real > precarga), desempate por índice. Reemplaza al FIFO,
   que cargaba en orden de cruce de umbral y despreciaba lo cercano nuevo
   tras girar la cámara.
2. **Presupuesto de IO por coste** (ficha AB + relectura F2/bgfx B4): cada
   sección declara su coste de carga (`loadCost`, 0 = 1); el tick tiene un
   techo de unidades (`ioBudget`); consulta del restante en el tick
   (`GST_IoLeft`) antes de pedir. Anti-hambre garantizado (ver DISEÑO).
3. **Precarga predictiva** (Godot/World Partition + velocidad): banda
   (loadDist, preloadDist] se encola en clase baja y un sesgo por la
   velocidad de la cámara adelanta lo que está EN la dirección de marcha.

## Qué se descarta y por qué

- **PVS precalculado por hoja BSP** (Quake T3): requiere compilación de
  mundo y mundo estático; el ABSORBER (matriz sección→secciones) queda
  declarado para v2 sin cambiar la API (secciones ya son las celdas).
- **Presupuesto en bytes reales de IO**: el núcleo no toca archivos (el
  ADAPTADOR carga bytes); el coste es un PESO declarado por sección
  (unidades abstractas) — mide presión de IO sin mentir sobre el disco.
- **Predicción por trayectoria completa / curvas de la cámara**: el delta
  de posición entre ticks basta y es determinista; extrapolación con
  inercia añade estado y fragilidad sin valor medido.
- **Hilo de carga asíncrono**: los jobs son dominio de gjob; el director
  declara QUÉ cargar y en qué orden, no CÓMO se ejecuta.

## Licencias

Núcleo C99 propio. Fichas: lectura-concepto (Godot MIT, bgfx BSD,
id Tech GPL-2.1 concepto-con-cita de rutas, Quake GPL-2 lectura-concepto).

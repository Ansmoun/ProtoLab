# REFERENCIAS — gmath (puerta 1, roadmap §2.1)

Qué se estudió, qué se adopta, qué se descarta y por qué. Sin transcripción
de código: concepto según la regla de adopción del cuartel.

## Handmade Hero — H2 replay/determinismo (ficha `bravo-H2-replay-determinismo.md`)

- **Qué mira**: la update del frame como función PURA de (estado, input);
  nada de azar global, reloj del SO u orden de hilos como fuente de
  entropía; el estado explícito se serializa y el replay es bit-exacto.
- **Qué adopta gmath**: el determinismo como CONTRATO, no como propiedad
  deseable. Toda operación es función pura de sus argumentos (sin estado
  global, sin llamadas que dependan del entorno); las comprobaciones del
  oráculo exigen el mismo hash bit a bit a -O0 y a -O2, y la golden de la
  suite es un volcado binario commiteado. Prohibición explícita de compilar
  con `-ffast-math` (rompe IEEE-754 y con ello el replay).
- **Qué descarta**: nada; no aplica maquinaria de plataforma.

## Filament — álgebra y calidad como contrato (roadmap §6.10, fichas F1/F2)

- **Qué mira**: tipos con UNIDADES y semántica fijadas por documento
  (direcciones normalizadas vs puntos, metros/radianes, convención de
  columnas); docs de referencia como producto; presupuestos como contrato.
- **Qué adopta gmath**: convenciones escritas ANTES del código y
  verificables: column-major, matrices que ACTÚAN (v' = M·v), forward -Z
  (mano derecha, como raylib/GL), quats (x,y,z,w) unitarios, planos
  n·p + d = 0 con n unitario, rayos con dir normalizado. Cada una está
  afirmada por un check del oráculo con número exacto.
- **Qué descarta**: SIMD AVX/NEON (fuera del hardware objetivo Celeron
  847); queda el techo del catálogo: SSE2 opcional con fallback escalar
  IDÉNTICO, verificado memcmp en el oráculo.

## id Tech 4 / Quake — ficha T3 BSP/PVS

- **Qué mira**: planos como primitiva de primera clase del mundo (clip,
  side, dist), frustum y vis por planos; la aritmética de planos de la
  época es la que sostiene culling y colisión.
- **Qué adopta gmath**: GM_Plane con `distToPoint`, `fromPointNormal`,
  `from3Points`, `rayIntersect` y signo EXACTO documentado (d = -n·p0), la
  convención que consumen gstream (frustum 6 planos), gphys y el futuro
  gbatch. Ray-AABB/OBB por slab con los mismos tmin/tmax canónicos.
- **Qué descarta**: nada que corresponda a este módulo (BSP/PVS es de
  representación de mundo, no de álgebra).

## Godot — ficha G19 variant / G13 main iteration (revisión de estilo)

- **Qué mira**: tipos de valor baratos por registro/pila, sin cabecera de
  objeto; el sistema de tipos matemáticos de Godot es de valor.
- **Qué adopta gmath**: semántica de VALOR en todo (structs planos
  devueltos/copiados, sin handles), sin malloc en ninguna ruta — el
  módulo entero no aloca un byte (verificable: ni una llamada de
  asignación en src/).
- **Qué descarta**: operadores C++ (somos C99); API de funciones planas
  `GM_Xxx()` según el contrato de casa §4.2.5.

## Tabla de adopción (puerta 1)

| Fuente | Concepto adoptado | Dónde queda |
|---|---|---|
| Handmade Hero H2 | determinismo bit-exacto como contrato | oráculo golden + -O0/-O2, README (contrato fp) |
| Filament | convenciones documentadas y verificadas | docs/DISENO.md §2, checks con números exactos |
| id Tech 4 T3 | planos/rayos canónicos de la época | GM_Plane/GM_Ray, ray-AABB/OBB slab |
| Godot G19 | semántica de valor, cero alloc | todo el header |

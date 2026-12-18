# ESTADO — ProtoLab/gdraw (catálogo §6.10 F0 #8)

- v0.1.0 (OMEGA, 2026-12-18, unidad U-5): F0 completo — núcleo de debug
  draw con streams como datos (puertas 1-7; puerta 8 = auditoría de par
  PENDIENTE).
  - Puertas 1-2 (commit 1feb13c, ANTES de código): docs/REFERENCIAS.md
    (fichas H2 determinismo + T7 frame memory + T1 cvars + B2 vistas +
    D27 buffers; descarta batching/sorter/atlas propio/persistencia) y
    docs/DISENO.md (API completa, tablas estáticas, determinismo,
    presupuesto 0.3 ms, compile-out).
  - `src/gdraw.h` + `src/gdraw_core.c`: GD_Init/Begin/End/View +
    GD_Line/AABB/OBB/Sphere/Text. Expansión a vértices EN la primitiva
    (End es O(1): sella contadores). Presupuesto en "primitivas
    cobradas": línea=1, cubo=12, esfera=3·SEG; cola fija MAX_PRIMS
    4096. Texto en pool del frame (cadena+NUL, entero o nada). Tabla de
    círculo cos/sin con la MISMA fórmula que repite el oráculo.
    Convención gmath: M column-major que ACTÚA (v' = M·v).
  - Oráculo F0 (gtest) 59 checks, 0 fallos: expansión exacta (12
    aristas en orden de inserción, corners por bit, círculos XY/XZ/YZ
    bit a bit), rechazo SIN efecto parcial (digest del frame idéntico),
    End idempotente, techo MAX_PRIMS/MAX_TEXT exacto, gemelos memcmp de
    TODOS los streams, frame memory (Begin descarga), golden del digest
    (gd_digest_v1.txt), fuzz 20k con modelo espejo de presupuesto/
    capacidad + invariante de tabla de aristas por AABB añadido.
  - Ghost test: compile-out -DGD_DISABLED, 9 checks (stubs = -1, sin
    explosión, view vacía).
  - Demo headless f0demo: 6/6 fases DEMO_OK (escena de depuración,
    presupuesto 62 prims, pool de texto, frame memory, determinismo ×2,
    coste).
  - ASan+UBSan limpio en 3 binarios (f0 + ghost + demo).
  - Presupuesto 2026-12-18 (GT_Budget, gcc -O2, 2000 muestras): frame
    completo de 680 prims (500 líneas + 100 AABBs + 50 OBBs + 10
    esferas + 20 textos) = 0.0070 ms ≤ 0.30 (roadmap §6.10 F1). Bajo
    sanitizers el límite corre ×4 (0.068 ms medidos, instrumentación).
  - BUGS cazados por el propio oráculo antes del commit: (1) la
    constante PI del oráculo era float y NO coincidía bit a bit con el
    literal double del núcleo (lección de la casa: la MISMA fórmula
    significa TAMBIÉN el mismo literal); (2) el espejo del fuzz asumía
    min=-b3/max=+b3 simétricos y el núcleo (correctamente) usa los
    min/max dados tal cual; (3) el test del OBB metía la traslación
    dos veces (en M y en centro) — el contrato es M rotación +
    centro aparte.
- Pendiente (F1): capa raylib `gdraw_raylib.h` consumidora de los
  streams + presupuesto por cvar; puerta 8 auditoría de par.

# REFERENCIAS — postfx (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. Fichas del cuartel leídas con citas verificadas.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `postfx/alfa-AB-postfx.md` (consume G1/B2) | A/B vs Godot compositor + bgfx views | **ADOPTAR 1 pendiente**: orden de cadena en DATOS con default canónico |
| `postfx/alfa-S2-sintesis-postfx.md` | contrato de hooks + vistas | YA ABSORBIDO en v0.4 (rlpf: 5 hooks + materialización on-demand) — verificar, no repetir |
| `godot/alfa-G4-ext-tonemapping.md` | Environment: tonemap enum cerrado + exposure/white como DATOS | **ADOPTAR ACES** como operador del enum (ya hay LINEAR/REINHARDT/FILMIC) |
| `bgfx/alfa-B4-transitorios.md` | transiciones de view/frame | **ADOPTAR CONCEPTO**: transición como estado de datos del pipeline, no código del juego |
| `idtech/alfa-T2-materiales-declarativos.md` | etapas de material declarativas | CONCEPTO ya respetado (cadena como dato) |
| `filament/alfa-F2-luz-fisica.md` | disciplina de exposiciones | CONCEPTO para exposure Q8 del tonemap |

## ADOPTA (con cita)

1. **Orden de la cadena en DATOS con default canónico** — alfa-AB:
   "orden declarado en datos (no fijo)" como capacidad de Godot/bgfx que
   nosotros no teníamos ("⚠️ orden canónico fijo"). Traducción:
   `RLP_Reorder(tipo, posicion)` reordena la cadena declarada; el orden
   canónico (paleta→cuantizar→dither→scanline→viñeta) queda como DEFAULT
   de Add. La época manda por defecto, el host puede decidir otra cosa.
2. **ACES como operador del enum de tonemap** — G4-ext: "TONEMAPPING como
   enum cerrado de operadores: LINEAR, REINHARDT, FILMIC, ACES, AGX
   (environment.h:65-71)". Añadimos RLPF_TM_ACES a la capa frame con
   aproximación Q8 entera (determinista, misma técnica que las curvas
   existentes); exposure/white ya son datos (`RLPF_ToneCfg`).
3. **BLOOM real de backend** — el tipo RLP_BLOOM existe en el núcleo
   desde v0.1 con peso 0.15 pero "el BACKEND aún no tiene su shader".
   F3 del roadmap lo exige ("bloom, ACES tonemapping, vignette"). Se
   implementa bright-pass + blur separable a 1/4 de resolución + aditivo
   (la técnica barata de la época, G4-ext glow como concepto).
4. **Transiciones como estado de DATOS del pipeline** — B4 (transitorios):
   la transición vive en el módulo (máquina de estados determinista con
   dt inyectado), no en el juego: FADE_OUT/FADE_IN (a negro) y FLASH
   (a blanco), con alpha Q8 y fase exacta; el backend dibuja el overlay
   DESPUÉS de toda la cadena. Uso: muertes, fin de nivel, impactos.

## DESCARTA (y por qué)

1. **AGX tonemapping** — G4-ext lo lista; es un operador de 2022+ para
   HDR amplio que our budget (Q8 entero, HD 2000) no aprovecha; ACES
   cubre el hueco. Re-evaluar si el pipeline pasa a HDR.
2. **LUT de corrección como textura 3D** (G4-ext adjustments) — costo de
   gestión de asset y de GL3.3 (texturas 3D) sin caso de uso en el
   catálogo actual; brightness/contrast quedan para el backend si F3 los
   pide.
3. **FSR2/TAA del hook final de Godot** — temporal reproj, fuera de
   presupuesto por completo (escala fija, época retro).

## Qué NO hace este módulo (frontera)

- No corrige geometría (eso es la escena); solo opera sobre el frame.
- Sin depth-of-field, motion blur ni SSR (presupuesto §5: cadena de 3
  pases ≤ 1.50 ms; el bloom corre a 1/4 de res por eso).
- No decide CUÁNDO transicionar: expone la máquina de estados; el juego
  la alimenta por su API.

## Code-first / neon-arena (Three.js, sin licencia detectada)

- **ADOPTA (concepto)**: grid procedural en unidades de mundo con ancho
  de línea derivado de la distancia a cámara para evitar aliasing. Se
  implementa como matemática headless `RLPF_GridMask*`; el shader GLSL es
  opcional, no requisito. No se copia el código JavaScript.

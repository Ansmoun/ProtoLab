# REFERENCIAS — gmat (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. Fichas del cuartel leídas con citas verificadas.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `gmat/alfa-S1-sintesis-gmat-P03.md` | síntesis del contrato S1 | BASE v0.2 absorbida (registro+cola radix+cache+next_pass); verificar, no repetir |
| `filament/alfa-F1-docs-materiales.md` | Materials Guide: bloque de datos | **ADOPTAR CONCEPTO**: modelo de shading elegible POR MATERIAL como dato; parámetros con tipo declarados |
| `godot/alfa-G2-materiales-shaders.md` | BaseMaterial3D + ShaderMaterial | **ADOPTAR**: enums→uniforms canónicos (los enums SON la interfaz); ShaderMaterial = instancia con parámetros sobre base |
| `idtech/alfa-T2-materiales-declarativos.md` | material declarativo de época | CONCEPTO ya respetado (material como datos) |
| `doom3/alfa-D1-render-materiales.md` | materiales/luces del depth-fill | CONCEPTO: el modelo de shading une material+luz en una sola tabla de interacción (F1) |
| `irrlicht/alfa-I2-materiales-fixed-function.md` | EMT_* + SMaterial | YA AUDITADO (alfa-ab-fase2-gmat: CONSERVAR+ABSORBER); estado por MATERIAL no por nodo |
| `verificacion/alfa-ab-fase2-gmat.md` | auditoría A/B de ALFA | deudas declaradas: backend de shaders es deuda de RLSW; esta unidad la sirve en DATOS |

## ADOPTA (con cita)

1. **Modelo de shading unificado como ENUM DE DATOS del material** —
   Filament F1: "Modelo de shading elegible por material: lit, subsurface,
   cloth, unlit, specular-glossiness — el material ESCOGE el modelo, no el
   renderer". Godot G2: tabla de modos `diffuse (lambert/lambert_wrap/
   burley/toon), specular (schlick_ggx/toon/disabled)` — "los enums SON la
   interfaz". Traducción C99: `GMatShading { UNLIT, LAMBERT, PHONG }` en
   `GMatDef` (epoca: sin PBR; FILTRO 1 de F1 descarta clearcoat/subsurface).
   El shading entra al hash de estado (cambia el pipeline).
2. **Uniforms reflejo de la API: tabla canónica por modelo de shading** —
   Filament F1: "parámetros y constantes declarados con tipo y rango;
   compilador con --reflect — metadata de reflexión en el artefacto".
   Godot G2: el generador "calcula offsets de uniforms". Traducción: cada
   modelo de shading tiene su TABLA de uniformes (nombre, tipo, slot)
   publicada como dato (`GMAT_UniformDescs`); el bloque de valores vive en
   el material (defaults) direccionado por slot; el backend lee la tabla,
   nunca hardcodea. Es la reflexión sin compilador: la API ES la tabla.
3. **Instancias de material con override por slot** — Godot G2:
   `ShaderMaterial : Material` con "HashMap de parámetros" sobre el shader
   base; "cache de remap/params con default por parámetro". Traducción:
   `GMatInst { base_id, override_mask, block[16] }` — crear hereda el
   bloque del base, set marca bit en la máscara, resolve = base con
   overrides aplicados. Cero malloc: storage del host.

## DESCARTA (y por qué)

1. **Modelos PBR de Filament** (clearcoat, iridescence, subsurface,
   dispersion) — F1 los declara fuera: "GPU moderna, fuera del presupuesto
   Celeron 847 (FILTRO 1)". Época: Lambert/Phong cubren el techo visual.
2. **Generador procedural de shaders de Godot** (BaseMaterial3D
   `_update_shader`, 6000 líneas) — G2: "la IDEA (enums→cadena de
   render_mode→shader) valor: sí", el código no. El backend GLSL llega en
   F1 (glight); aquí la unificación vive en la tabla de uniforms.
3. **Parser de lenguaje de shaders propio** (shader_language.cpp 12k
   líneas) — fuera: los materiales se declaran por API/enums en C99.
4. **UBOs por material / uniform sets de RenderingDevice** — G2: "detalle
   de Vulkan"; el bloque float[16] plano por material es el equivalente
   GL 3.3 sin abstracción.

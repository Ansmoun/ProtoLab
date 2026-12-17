# ganchos — REFERENCIAS (puerta 1)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código existente del repo.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta ganchos |
|---|---|---|
| `ganchos/alfa-AB-ganchos.md` (A/B contra Godot G3/G4, Irrlicht, bgfx) | si el concepto de socket/hardpoint existe como pieza standalone en referencias | VEREDICTO CONSERVAR: el concepto vive SOLO como detalle del scene graph de cada motor (Irrlicht animators/dummy nodes, Godot Node3D markers); como pieza autocontenida con presupuesto y sin malloc no hay alternativa. ganchos conserva: anclas nombradas, composición mundial en 1 pasada padres-primero, salida dual 3D+2D, cero malloc tras init. |
| `ganchos/bravo-AB-ganchos.md` (A/B contra Godot G1-G53, Xash3D, Defold, LÖVE, Phaser) | capacidades exactas de acoplamiento en 5 motores leídos con citas | Tabla de capacidades verificada: Godot `RemoteTransform3D` (remote_transform_3d.h:35/:55) empuja SOLO rígido y a UN remoto — de aquí se confirma la utilidad de nuestros slots múltiples (`GA_AttachmentsOf`) y del damp `GA_SMOOTH` que NINGUNA referencia tiene; `BoneAttachment3D` (bone_attachment_3d.h:35/:80) marca el hueco único (enganche a hueso, espera ganim P-07). El damp de GA_SMOOTH se documenta como decisión propia sin contraparte. |
| `godot/bravo-G30-node.md` + docs/MOTOR.md §2 | composición jerárquica de transforms en un grafo | `world = parentWorld ∘ local` compuesto por frame; en Godot el orden lo da el árbol de escena — ganchos lo hace DETERMINISTA por contrato: el orden de declaración ES el orden de resolución (pasada topológica gratis, sin recursión). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto: misma entrada → misma salida | El resolve es función PURA de (declaraciones + transformadas de hospedadores + dt): mismo input → mismas mundiales bit a bit. El fuzz con gtest usa dt BINARIOS (1/64, 1/128 — sin deriva FP) y golden byte a byte del estado final con hash FNV-1a. |
| `verificacion/*` (práctica de la casa) | verificación entre pares re-corriendo oráculos y goldens | El fuzz emite reporte gtest unificado (una línea por grupo, contadores exactos) para que un par lo re-produzca con `diff`; golden con modo de regeneración explícito (`GT_UPDATE_GOLDEN=1`) + `cmp`. |

## Práctica del repo que ganchos ya sigue

- Óracle propio 353/353 con invariante de composición exacta (hijo ==
  compose(padre, local)) y lápidas de ids estables tras Detach.
- Presupuesto medido: 0.0049 ms con 128 anclas en cadena + 128
  acoplamientos (contrato ≤ 0.05 ms) — README.
- ×gphys 26/26: integración solo por API pública de ambos módulos.

## Qué se descarta y por qué

- **Scene graph general con recursión** (Godot/Unreal): el orden de
  resolución dependería del árbol construido en runtime; el contrato de
  ganchos es UNA pasada O(n+m) con orden declarado — más barato y
  reproducible.
- **Watcher del renderizador / listeners**: retarda y oculta el coste;
  ganchos resuelve cuando el frame lo pide y el consumidor consulta
  cacheado O(1).
- **Física de tela en el retardo (spring completo)**: GA_SMOOTH es damp
  exponencial + nlerp — barato, estable y sin estado oculto; un spring
  real necesita integración sub-step y rompe el determinismo por dt.
- **Ciclos y orden topológico general**: el error honesto
  (padre-no-declarado = GA_ERR_ARG) elimina la clase entera de ciclos.
- **Dependencias externas** (GLM, grafos de escena): matemáticas propias
  mínimas vec3/quat (~100 líneas), lección de la era.

## Licencias

Cero código externo: todo el módulo es implementación propia C99. Las
fichas son lectura-concepto (GPL concepto-only, sin copia de código);
Godot se citó por ruta de archivo, no por fragmento.

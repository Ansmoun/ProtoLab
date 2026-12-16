# gassets — bases ADOPTADAS: miniz (.pak) + cgltf (glTF) (P-02)

Regla de adopción del admin (2026-12-15): base open-source madura + capa fina
amigable propia. Adoptado:
- **miniz** (MIT/(packaging), vendored `vendor/miniz*.{c,h}` + licencia): el
  contenedor `.pak` es un **zip** — formato abierto, herramientas existentes,
  streaming por entrada. (`vendor/miniz_export.h` es un stub nuestro para
  builds estáticos, documentado.)
- **cgltf** (MIT, vendored `vendor/cgltf.h`): parser glTF 2.0 en 1 header —
  el "asset de autor" 3D. Nuestro formato intermedio compilado se deriva de
  su modelo de datos.

## Demo validada (`make run`, headless) — 11/11 PASS

| # | Característica | Oráculo |
|---|----------------|---------|
| 1 | Empaquetar 3 payloads en .pak | 3 entradas, nombres exactos |
| 2 | Leer de vuelta por nombre | bytes íntegros |
| 3 | Estadísticas del contenedor | entry[1] = `sonidos/paso.wav` |
| 4 | glTF mínimo parseado | 2 nodos, 1 malla, atributo POSITION |
| 5 | .pak corrupto | fallo detectable sin crash |

## Qué sigue siendo NUESTRO (no adoptable)

- **Formato intermedio compilado** (`.gw`?): binario propio con ids/dependencias
  por módulo (texturas compiladas, audio pre-decodificado, escenas aplanadas)
  — el pipeline "autor → compilador → runtime" de los motores serios.
- **Hot-reload**: watchers + recompilación de entrada individual del .pak
  (miniz lo permite: añadir/reemplazar entradas in-place).
- **Ids y dependencias** entre assets, y el índice del contenedor.

## Hallazgo del demo

La primera corrida duplicó entradas: nuestra macro `CHECK` evaluaba la
condición DOS veces y `add_mem` tiene efectos. Corregido — lección para la
capa fina: los oráculos también se auditan.

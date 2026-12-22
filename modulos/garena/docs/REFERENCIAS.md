# garena — REFERENCIAS

| Fuente | Adopta | Descarta |
|---|---|---|
| Counter-Strike 1.6 / diseño de mapas de Dust2 y mirage (conceptos de level design) | Dos sites, rutas largas y cortas, cobertura, alturas, rampas y escaleras legibles | Geometría, texturas, assets, código o nombres copiados |
| VRM humanoid / convención de huesos (concepto) | Proporciones y roles de caderas, spine, cabeza, extremidades | Dependencia de VRM, GANIM o skinning externo para el fallback |
| MakeHuman y maniquíes low-poly (concepto visual) | Cuerpo simple de esferas, cápsulas y cajas legible sin assets | Texturas realistas o mallas con licencia no verificada |
| gmath de ProtoLab | Vec3, Quat y Mat4 por API pública | Álgebra duplicada |

No se copió código ni contenido de CS 1.6. La arena es una interpretación
original de sus principios de level design. El fallback humanoide es
original y no requiere una malla externa; si el llamador enlaza `mesh_id`, el
módulo guarda la referencia y deja el skinning a la API pública correspondiente.

## Límites deliberados

No hay física completa, IA, red, audio, animación de mesh externa ni render
GPU en el núcleo. El demo visual es software y sirve para verificar que los
datos procedurales son visibles, no para declarar un renderer maduro.

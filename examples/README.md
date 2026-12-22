# Ejemplos de módulos

Cada subcarpeta contiene los demos y ejemplos de un módulo. El contenido
procedente de `modules/<módulo>/demo/` vive aquí, en `examples/<módulo>/`.

`modules/` solo contiene los módulos y sus fuentes, documentación y Makefiles.
Los Makefiles siguen ejecutándose desde `modules/<módulo>/` y referencia estos
ejemplos con `../../examples/<módulo>/`.

Para ejecutar un ejemplo desde la raíz, usa el target correspondiente del
módulo, por ejemplo:

```sh
make -C modules/audio demo
make -C modules/gmath glshot
```

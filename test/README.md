# Pruebas y smoke tests

Cada subcarpeta contiene las pruebas de un módulo. El contenido procedente de
`modulos/<módulo>/tests/` vive aquí, en `test/<módulo>/`.

Los Makefiles siguen ejecutándose desde `modulos/<módulo>/` y referencia estas
pruebas con `../../test/<módulo>/`.

Desde la raíz puedes ejecutar:

```sh
make -C modulos/audio test
make verify
```

`make verify` recorre los módulos que exponen un target `test`; `make
verify-asan` añade la comprobación ASan disponible.

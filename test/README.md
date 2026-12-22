# Pruebas y smoke tests

Cada subcarpeta contiene las pruebas de un módulo. El contenido procedente de
`modules/<módulo>/tests/` vive aquí, en `test/<módulo>/`.

Los Makefiles siguen ejecutándose desde `modules/<módulo>/` y referencia estas
pruebas con `../../test/<módulo>/`.

Desde la raíz puedes ejecutar:

```sh
make -C modules/audio test
make verify
```

`make verify` recorre los módulos que exponen un target `test`; `make
verify-asan` añade la comprobación ASan disponible.

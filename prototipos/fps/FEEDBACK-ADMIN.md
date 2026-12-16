# FEEDBACK ADMIN — prototipos/fps (primera prueba jugable en máquina real)

Fecha: 2026-12-16 (~20:40 VET) · Build: main `3a9f334` · Máquina: `void`
(ant/mvp, raylib 6 en `~/Descargas/raylib/src`, X11 nativo, GPU real).

## Veredicto

"El proyecto va en la dirección correcta." El lado más fuerte: la
cámara se siente muy muy bien. Las partículas funcionan (pulir).

## Lo que falla o falta (prioridad de corrección)

1. **Movimiento** — el jugador no puede desplazarse, solo inclinar la
   cabeza. Es la carencia más grave: sin WASD no hay shooter.
2. **IA enemiga inexistente** — los bloques enemigos no se mueven
   (está el módulo fps_bots, pero la demo no lo pone en juego).
3. **Sin assets** — la demo corre con primitivas; el soldado_tactico.glb
   aligerado (4.5 MB) ya está en assets/ pero la demo no lo carga
   (stub fps_glb_stub.c). Integración pendiente (unidad OMEGA).
4. **Minimapa mal posicionado** — no muestra las cosas donde deberían
   estar (mapeo coordenadas mundo -> minimapa por revisar).
5. **Sin menú de bienvenida** — arranca directo al juego.
6. **HUD básico** — la distribución se ve bien, le falta contenido/pulido.

## Lo que funciona bien

- Cámara: la sensación de vista en primera persona es muy buena.
- Partículas: funcionan; hay que pulirlas.
- HUD: la distribución es correcta.
- Compila y corre limpio en la máquina del admin con el Makefile de main
  (RAYLIB_HOME=~/Descargas/raylib/src).

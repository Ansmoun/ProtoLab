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

---

## Ampliación 2026-12-16 (~21:00 VET) — segunda ronda de feedback + análisis del hueco de tests

### Nueva observación del admin

- "El testeo que hace la IA no sirve": el log muestra 84 checks ok
  (caminar, bots que persiguen, granadas, golden byte a byte...) pero en
  el juego real "ni la mitad de las cosas ocurrieron".
- La pistola no acompaña la dirección de la cámara al girar (viewmodel
  desacoplado del yaw/pitch).
- La IA SÍ se mueve y dispara, pero es "horrible": se necesita un
  sistema de bots por entrenamiento y evolución (estilo antena evolutiva
  de la NASA: poblaciones que compiten y mutan hacia comportamientos
  ganadores), no estados finitos escritos a mano.
- Sonidos de lanzar granada y explosión: sobresaturados (clipping).
- Otros detalles menores sin especificar aún.

### Por qué pasaron los tests y el juego no lo mostró (análisis honesto)

Los 84 checks no prueban la demo: prueban el NÚCLEO. Son tests headless
de `src/fps_core.c` + módulos, en un mundo determinista propio. La demo
(`demo_fps.c`) es otro binario que consume ese núcleo "solo por API
pública" y compila con stubs (`fps_glb_stub.c`, `fps_collide3d_stub.c`).
Ejemplos concretos del hueco:

- El núcleo SÍ camina (test ok) pero `demo_fps.c` no conecta WASD al
  tick del núcleo: en la demo solo se gira la cabeza.
- El núcleo SÍ tiene bots que patrullan/persiguen (tests ok) pero la
  demo no los instancia de la misma forma.
- Nada verifica el BINARIO de la demo: no existe un test de humo que
  compile `demo_fps.c` y confirme que input -> core -> render están
  cableados.

Conclusión: el oráculo mide unidades del núcleo, no el ensamblaje. La
demo puede estar rota aunque el núcleo esté verde. Hasta que exista un
smoke test de integración de la demo (o se fusione el cableado de
OMEGA, que usa el núcleo completo), los checks verdes NO garantizan que
lo que juega el admin refleje los tests.

### Acciones derivadas

- A-111 (cuartel): prioridades actualizadas — smoke test de integración
  de demo_fps como prerrequisito, viewmodel acoplado a cámara, IA por
  evolución como línea futura (no sustituye arreglar el movimiento),
  auditoría de audio (limitador/normalización en sfx de granada y explosión).

---

## Resolución COORD (2026-12-17) — ronda 1 y 2 sobre el binario de la demo

Rama: `vibe/fps-fix-admin-145b7d` (desde main). Los fixes atacan la DEMO
(`demo_fps.c`), no el núcleo: los tests del core seguían verdes en todo
momento (golden espejo byte a byte intacto).

1. **Movimiento WASD (causa raíz hallada)** — `demo_fps.c` NUNCA llamaba
   `GI_Init`: ginput quedaba sin inicializar, `GI_AddAction` devolvía -1,
   los bindings apuntaban a la acción -1 y `GI_Down("adelante")` era
   siempre false. El ratón funcionaba por ser raylib crudo. Por eso el
   admin "solo inclinaba la cabeza" y los 84 checks del núcleo no lo
   vieron (el núcleo se prueba con su propio GI_Init). Fix: `GI_Init(NULL)`
   en `enlazar_input`.
2. **Minimapa/radar** — se dibujaba con doble flip (posicionado abajo-
   izquierda en raylib real y blips en espejo: lo DELANTE quedaba ABAJO,
   el cono apuntaba para abajo). Fix: pantalla real, radar arriba-
   izquierda, blanco delante = arriba del centro; granadas y ping con el
   mapeo corregido.
3. **Viewmodel desacoplado** — el arma low-poly se dibujaba con DrawCube
   (axis-aligned): posición correcta pero CERO rotación con la cámara.
   Fix: `draw_caja_rot()` hornea los 8 vértices con rotY(yaw)·rotX(pitch)
   (misma lección RLSW del AK) y pinta las 6 caras: el arma acompaña a la
   cámara en yaw y pitch.
4. **Menú de bienvenida** — ahora arranca en menú (título, controles,
   "CLIC o ENTER para jugar"); el cursor queda libre hasta entrar y
   DisableCursor ocurre al empezar. Las capturas headless (FPS_SHOT)
   siguen entrando directo, sin menú.
5. **Bots en juego y legibles** — 3 bots (antes 2) y render de soldado
   (cuerpo + cabeza) en vez de bloque: se lee como enemigo. La IA por
   evolución (estilo antena NASA) queda como línea futura acordada; no
   sustituye a tener el juego caminando.
6. **Audio saturado** — los sonidos procedurales superaban amplitud 1.0 y
   se recortaban con clamp duro (paso ×1.6, whoosh de granada ×1.5,
   aterrizaje ×1.1, explosión ×2.2 = distorsión). Fix: normalización de
   pico a 85% por onda; sin recorte audible.
7. **Smoke test de integración (acción A-111)** — target `make humo`:
   compila y ENLAZA el binario de la demo (verifica el cableado
   input->core->render que los tests del núcleo no cubren) y, con
   display, corre 90 frames headless dejando build/humo.png.

Pendiente de esta ronda (documentado, no oculto):
- **Assets**: el soldado_tactico.glb sigue sin cargarse en la demo (el
  stub gassets-GLB carga el AK del viewmodel; integrar el personaje con
  animaciones es la unidad OMEGA pendiente).
- **IA por evolución**: línea futura (decisión de la ronda 2).

Verificación: `make test` VERDE, `make asan` VERDE (golden espejo byte a
byte sin cambios), demo compila con -Wall -Wextra 0 warnings.

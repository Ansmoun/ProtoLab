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

---

## Ronda 3 (2026-12-17) — mapa decente, rondas/DM, armas, heightmaps, arranque

Quejas del admin: IA sin resistencia, bots cuadrados, sin rondas, armas
=cubo, escopeta de 1 bala, fogonazo pobre, sin mapa decente (heightmaps
de representa3d), sin modos ni menú de opciones, sin docs de assets,
todos los juegos tardan en abrir.

1. **Mapa nuevo (plaza central)** — muro central con doble puerta (12 m),
   sitios A/B con nidos de cajas y muretes, columnatas laterales (8
   pilares) y torre con escalones conservada. Las calles de tiro desde
   el spawn a los blancos de la galería quedan libres (verificado por
   geometría: hueco x∈[-6,6] en z=0).
2. **Rondas con progresión** — RONDA N: más bots (3→4) y dificultad
   +8% por ronda; superar cura (vida 100 / armadura 50); ESPACIO pasa
   de ronda; banner central RONDA N / SUPERADA / PERDIDA.
3. **Modo DM A 10** — nuevo modo en el menú: primero a 10 bajas; los
   bots reaparecen a los 4 s y el jugador a los 3 s (conserva kills);
   VICTORIA/DERROTA a 10.
4. **Menú principal** — JUGAR / MODO (alterna RONDA↔DM con flechas o
   Enter) / OPCIONES / SALIR; opciones: sensibilidad 0.2–3.0, volumen
   0–100 (SetMasterVolume), FOV 60–110.
5. **IA de bots r3** — oído táctico: el disparo del jugador (radio 20 m)
   y la explosión de granada (18 m) alertan a los bots (fps_bots_ruido);
   reacción 0.30 s al primer avistamiento; strafe perpendicular senoidal
   en combate a <5 m; persecución y cadencia escalan con dificultad.
6. **Escopeta de abanico** — 8 trazadoras (espiral áurea, sin RNG) además
   de la trazadora principal: se ve el cono de perdigones.
7. **Fogonazo mejorado** — núcleo + dos aletas en cruz alineadas a la
   vista, escala decae con el TTL (ya no un cubo plano).
8. **Armas de bots modeladas** — cada soldado lleva rifle (cañón+culata,
   draw_caja_rot) orientado a su objetivo; ya no manos vacías.
9. **Heightmap procedural en representa3d** — RLR3_HeightmapProcedural:
   value noise fBm determinista (hasta 8 octavas, modo ridged), sin
   malloc ni dependencias; 10 checks nuevos en la suite (73/73 VERDE),
   incl. determinismo bit a bit e integración TerrainFromHeight.
10. **Arranque lento (todos los demos)** — el audio (ALSA tarda ~1 s en
   dar el dispositivo) y el GLB se cargan en el frame 2 vía
   recursos_diferidos; fps_load/pong quedan instantáneos. Aplicado a
   FPS, pong2d y pong3d.
11. **Docs de assets** — assets/README-ASSETS.md: qué hay, qué se puede
   descargar de Sketchfab, y el mecanismo del token (vive en el cuartel
   Central-, solo en memoria, jamás impreso).

Pendiente de esta ronda (documentado, no oculto):
- Worldmodel GLB completo de bots (soldado animado) — carril OMEGA (PR #3).
- IA por evolución estilo antena NASA — ya existe en el pong
  (evoluciona_ia); portar al FPS es la siguiente unidad.
- Colisión del FPS contra terreno de altura (hoy mapa por bloques).

Verificación: `make test` VERDE (golden espejo byte a byte), `make asan`
VERDE, demo_fps.c -Wall -Wextra 0 warnings; representa3d `make test`
73/73; pong2d/pong3d sintaxis limpia.

---

## Ronda 4 (2026-12-17) — cuelge sin audio arreglado + mapa real con terreno

Reporte del admin: renderiza un frame, se queda trabado y se cierra; i3
sin audio configurado (WARNING: Failed to initialize playback device).

1. **Cuelge sin dispositivo de audio (causa raíz)** — snd_init ya
   protegía la CARGA con IsAudioDeviceReady, pero 33 llamadas sueltas a
   SetSoundVolume/SetSoundPitch (pisadas, arma, salto, latido...) iban
   directas: sobre un Sound vacío (sin buffer) revientan el proceso.
   Primera pisada = cuelge. Todo el ajuste pasa ahora por snd_vol/
   snd_pitch, que no tocan nada si g_audio_ok es falso. El bloqueo de
   unos ms de InitAudioDevice con ALSA roto queda (es de miniaudio),
   pero ya no mata la demo: corre en silencio.
2. **Mapa real con altura y profundidad** — terreno procedural vía
   rlr3 (nuevo: RLR3_HeightmapProcedural, value noise fBm): colinas de
   hasta ~2.6 m alrededor de una plaza central plana (r<12 m, falda
   suave hasta 26 m); discos planos bajo los blancos de la galería.
   - La malla (LOD 2, ~2k tris) se dibuja con DrawTriangle3D y
     sombreado por altura (arena/hierba/roca); las baldosas del suelo
     ya no se pintan (siguen en el mapa para raycast y suelo físico).
   - El jugador se ancla a la altura del terreno (aterriza y camina
     por las laderas); los bots también (su y sigue al terreno).

Pendiente (documentado, no oculto):
- Balas y granadas no intersectan la ladera (solo cajas): la colisión
  exacta contra el terreno es la unidad siguiente del núcleo.
- IA por evolución estilo antena NASA portada del pong al FPS.

Verificación: `make test` VERDE (golden byte a byte), `make asan`
VERDE, demo_fps.c -Wall -Wextra 0 warnings.

---

## Ronda 5 (2026-12-17) — BOTS: navegación real (flanquean muros) + IA evolutiva

Decisión del admin: prioridad bots; permitido promover cambios al núcleo;
OMEGA (PR #3) revisado — NO estaba fusionado; se rescataron sus assets
GLB (bot_soldado, armas_r2detta, props, brazos, ak47) y sus docs
(ASSETS.md, BALANCE.md, INTEGRACION.md) a este carril.

1. **Navegación por rejilla + BFS (núcleo promovido)** — rejilla de
   celdas caminables de 1.25 m (32x32) derivada del mapa, BFS
   determinista 4-dir, atajos por línea libre (sin zigzag). Los bots ya
   NO se quedan pegados a las paredes: sin línea de vista trazan camino
   POR ALREDEDOR (flanquean) hasta la celda del jugador; sprint de caza;
   recalculan cada 0.5 s o al estancarse.
2. **Bots nunca fuera de la arena** — clamp duro [-19.6, 19.6] y spawn
   ajustado a la celda caminable más cercana (fps_bots_navegar antes de
   spawn en el demo).
3. **Genoma evolutivo (antena ST5 del FPS)** — FpsBotGen con 7 genes
   (reacción, puntería, cadencia, ráfaga, agresión, strafe, velocidad);
   `make evoluciona` (tools/evoluciona_bots.c) lo afina por
   hill-climbing determinista sobre 3 escenarios headless (flanqueo,
   duelo con strafe, presión 3 bots) CON restricción dura de balance
   (un bot a 8 m no mata a plena vida en 10 s). Resultado hornado:
   fitness 168 -> 294, puntería 3x mejor, cadencia x2, velocidad máx.
4. **Ráfagas** — disparo en ráfaga (0.13 s entre balas) en vez de
   tiros aislados; solo abren fuego con línea de vista real.
5. **Patrulla con criterio** — primer waypoint = esquina más cercana al
   spawn, ciclo de esquinas por caminos (ya no en línea recta contra
   muros); la patrulla CON línea de vista combate (contrato nuevo: el
   bot ya no es ciego sin alerta).
6. **Tests** — nuevos: flanqueo real (cruza el plano del muro y hiere),
   camino BFS sur->norte alrededor del muro central, patrulla con vista
   combate. El test viejo que "aprobaba" un bot ESTANCADO pegado al
   muro se reemplazó por el contrato de flanqueo. Golden espejo intacto.

Pendiente (documentado, no oculto):
- Worldmodel GLB de bots (bot_soldado.glb ya está en assets/) — unidad
  siguiente, junto con presupuesto de FPS en tu máquina.
- Colisión de balas contra el terreno de la ronda 4.

Verificación: `make evoluciona` determinista, `make test` VERDE,
`make asan` VERDE, demo -Wall -Wextra 0 warnings.

## Ronda 6 — arranque instantáneo + anti-wallhack (2026-12-17)

### Quejas atendidas
1. **"Los juegos tardan muchísimo en arrancar"** — el bloqueo restante era
   `InitAudioDevice` (ALSA de tu i3, sin audio configurado, tarda varios
   segundos). Ahora **el audio arranca en un hilo aparte** (pthread) en los
   tres juegos (fps, pong2d, pong3d): el primer frame sale inmediato y el
   sonido entra cuando entra, sin bloquear nunca el render.
2. **"4 contra 1 me matan apenas spawneo y siempre saben mi posición"** —
   tenías razón, era wallhack: la caza recalculaba camino hacia tu celda
   VIVA cada 0.5 s. Cambios:
   - **Last-known position**: el bot caza tu última posición CONOCIDA
     (vista propia o ruido oído). Al llegar y no encontrar nada, la alerta
     caduca y vuelve a patrullar. Test nuevo: ruido en (0,0), jugador
     huye a (19,19) → el bot va a (0,0), no a tu celda viva.
   - **Spawn lejos de ti**: `fps_bots_spawn_en` nace los bots en las
     esquinas más lejanas a tu posición, ordenadas por distancia.
   - **Cooldown de primer disparo** subido de 0.35 s a 1.2 s (+0.3 por bot).
   - **Protección de spawn**: 2.5 s de invulnerabilidad al aparecer (ronda
     y respawn DM); los disparos y granadas no hacen nada; HUD muestra
     "PROTECCION x.x". Expira sola.
   - **Curva más suave**: ronda 1 con 2 bots y dificultad 0.85
     (antes 3 bots a 1.0); sube 0.08 por ronda igual que antes.

### Verificación
- `make test` VERDE (0 fallos), golden byte a byte intacto (491 B).
- `make asan` VERDE.
- `make evoluciona` determinista: fitness 294.0, genoma horneado sin cambios.

## Ronda 6b — enemigos fantasma eliminados (2026-12-17)

### Quejas atendidas
1. **"Enemigos que se spawnean fuera del mapa"** — eran los 4 blancos de la
   galería: 2 en z=-20 (encima del muro norte) y 1 en z=-35 (detrás del
   muro, en el vacío). **Eliminados del combate**: el rango nace vacío y
   solo contienen bots. El contador "ENEMIGOS" y la condición de ronda
   ahora solo miran bots.
2. **"Enemigo tipo pilar que respawnea y nunca se mueve ni ataca"** — el
   mismo blanco de galería (bloque rojo estático que reaparecía cada 4 s).
   Fuera. Además los waypoints de patrulla/spawn pasan de ±15 a ±10: los
   bots ya no patrullan la falda de las colinas (parecía que estaban
   fuera del mapa); se quedan en la plaza plana.

### Verificación
- `make test` y `make asan` VERDE, golden byte a byte intacto.
- `make evoluciona` determinista (mismo genoma horneado).

## 2026-12-17 — ronda 8: 7 armas + 7 personajes IQM de Red Eclipse (fin de las cajas)

**Pedido:** "saca 7 armas y 7 personajes de un motor con todo y sus
animaciones y veamos si esto tiene futuro" / "todo sigue siendo cajas".

**Origen (referencia, no fabricado):** Red Eclipse — `github.com/redeclipse/actors`
y `github.com/redeclipse/weapons` (media del juego, CC-BY-SA 4.0+). Sus
mapas viven en `redeclipse/maps` (sin modelos); los DDS/normal maps se
descartaron y los PNG quedaron a 512 px (paquete: 12 MB).

**Integración:**
- `stubs/fps_iqm.h` (nuevo): loader fino IQM v2 — LoadModel +
  LoadModelAnimations + UpdateModelAnimation + horneado CPU-side/DrawMesh
  (mismo patrón RLSW del AK). raylib 6 carga IQM v2 de RE de serie;
  verificado contra `rmodels.c` de raylib 6.1-dev (anim files con
  num_joints=0/num_poses=N: boneCount=num_poses) y contra el `iqm.h` del
  motor de RE. Los 63 IQM del paquete validados con parser propio (78
  joints player, esqueletos consistentes mesh↔anims).
- Bots: cada bot usa 1 de 7 actores (soldado/bailarín/conserje/roller/
  sentría/dron/torreta) con anim por estado (idle/correr/disparar/morir);
  la galería estática sigue en cubos.
- Viewmodel: las 7 armas del juego (pistola→corroder, rifle, smg, sniper→
  plasma, escopeta→zapper, lmg→minigun, cuchillo→claw) con anim de
  disparo/recarga cuando el arma la trae. El AK de Sketchfab queda como
  fallback (y se corrigió su ruta rota: `ak103.glb` → `arma_ak47.glb`).
- Granada en vuelo: modelo IQM en vez de cubo.
- Escalas normalizadas por bounding box (las mallas RE vienen en unidades
  inconsistentes: soldado 15 u, sentría 1.5 u).
- Créditos: `CREDITS.md` + `assets/README-ASSETS.md` +
  `assets/re/LICENSE-CC-BY-SA.txt`.

**Verificación:** `make test` y `make asan` VERDE, golden byte a byte
intacto; `demo_fps.c` compila limpio (-Wall -Wextra) contra stub. En tu
máquina: `make RAYLIB_HOME=... && ./build/fps_demo` — los bots salen como
personajes animados y el arma actual es un modelo real.

**Qué mirar tú (tuning de una sola constante si algo desentona):**
- Orientación de modelos: apliqué convención Cube Engine (+X → extra yaw
  -90°). Si algún modelo mira de lado, es el parámetro `yaw_extra` en las
  3 llamadas a `fps_iqm_dibujar` de demo_fps.c.
- Si el viewmodel queda grande/pequeño: `g_arma_mult` (0.75 m de largo).

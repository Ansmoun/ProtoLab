# ESTADO — prototypes/fps (carril BETA)

## 2026-12-16 — B-F120 v0.1.0 (destello al botar el casquillo)

**Qué:** en el primer bote del casquillo (rama de rebote B-F67/B-F68,
solo casquillos: los efectos chispa siguen en silencio), nacen 2 micro
chispas naranjas (efecto B-F103, ttl 0.35 s) con vel determinista
(±0.4, 1.2, ±0.3). Vincula el clink de audio con feedback visual.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por DBG temporal (retirado antes del commit): 2
botes x 2 chispas = 4 spawns en 90 frames (el casquillo del disparo
f31 bota en f80). A/B por píxeles descartado: los spawns reordenan el
ring buffer (lección 5). Sin recursión: los destellos son chispa y la
rama de bote la excluye.

## 2026-12-16 — B-F119 v0.1.0 (soplo de smoke en la boca por disparo)

**Qué:** cada disparo de arma de fuego (ev.golpe, no melee) suelta una
nube de smoke pequeña (efecto B-F40, ttl 0.6 s) medio metro delante de
los ojos, en la boca del arma. Complementa el smoke de ráfaga B-F61
(solo al soltar el gatillo tras >=3).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por DBG temporal (retirado antes del commit): 2
soplos en 40 frames (cadencia de disparo del rifle). El A/B por píxeles
es inconcluso: crear efectos reordena el ring buffer y difumina toda la
escena (lección 5 de RLSW, +91k px de ruido de reordenado).

## 2026-12-16 — B-F118 v0.1.0 (bajas de ronda en el banner)

**Qué:** el banner de cierre muestra "BAJAS %d" (bajas del jugador en la
ronda): nuevo campo bajas_ronda, a 0 en los dos resets, ++ en la rama
de baja (junto a racha B-F96). Completa el bloque PRECISION / MEJOR
RACHA / BAJAS sobre la pista de reinicio.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por captura A/B f40 (FPS_RONDA=1, stash y
rebuild): banda y 176-192 pasa de 0 a 305 px del tono HUD, sin solape
con PRECISION/MEJOR RACHA. El contador (++ en hitkill) se verifica por
inspección: el escenario determinista no da bajas del jugador en
carreras cortas (nota igual que B-F113).

## 2026-12-16 — B-F117 v0.1.0 (tajo visual del cuchillo)

**Qué:** al atacar con el cuchillo (flanco de fire, arma melee), un arco
blanco de radio 40 px alrededor de la cruz barre 55° y se apaga en
0.18 s (campo tajo_ttl, decae junto al hitmark). Sin crosshair con
cuchillo (B-F36), el tajo da feedback de swing que antes solo existia
en audio (B-F35).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por captura A/B f33 (FPS_ARMA=c, stash y rebuild):
+115 px del tono blanco (224,224,224) en el cluster nuevo, centrados en
x (306-343 de 640); el arco aparece sobre la cruz (y 159-167): el flip
manual de la nota RLSW del hitmarker invierte el lado del barrido,
visualmente equivalente.

## 2026-12-16 — B-F116 v0.1.0 (polvo al aterrizar)

**Qué:** en el hook de aterrizaje B-F32 (grounded con prev en el aire),
nace una nube de polvo (efecto B-F104, ttl 0.9 s, más duradera que la
del paso B-F115) en los pies del jugador. Andamio nuevo FPS_SALTA=1
(fuerza salto continuo en modo shot).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por DBG temporal (retirado antes del commit): con
FPS_SALTA=1, 2 aterrizajes en 80 frames (cadencia de rebote ~39
frames). A/B por píxeles descartado: el salto mueve cámara y arma
(ruido de movimiento, lección B-F76).

## 2026-12-16 — B-F115 v0.1.0 (polvo en cada paso al esprintar)

**Qué:** en el hook de pisadas B-F18 (cruce de fase PI del head-bob),
si el jugador esprinta y está en el suelo, nace una nube de polvo
(reutiliza el efecto B-F104, beige que crece, 0.7 s) en sus pies.
Andar normal y sigilo no generan polvo. Andamio nuevo FPS_CORRE=1 para
verificación (fuerza sprint en modo shot).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por DBG temporal (retirado antes del commit): con
FPS_MOVE=1 FPS_CORRE=1, 9 polvos en 60 frames (cadencia ~6 frames,
un paso por cruce de fase). El A/B por píxeles es inconcluso aquí: el
sprint mueve la cámara y el arma (lección B-F76, ruido ~500-2000 px),
así que la señal visual queda bajo el ruido de movimiento.

## 2026-12-16 — B-F114 v0.1.0 (latón propio para SMG, sniper y LMG)

**Qué:** completa el tinte de casquillo por arma de B-F112: SMG latón
rosado (230,170,115), sniper acero azulado (185,200,225), LMG latón
oscuro (140,110,60). Rifle y cuchillo siguen con el dorado genérico.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por captura A/B f36 (FPS_ARMA=l / s con stash y
rebuild; SMG con andamiaje FPS_DBG temporal, retirado antes del commit;
histograma de clusters //8): LMG dorado (120,216,248) → (56,104,136)
±840 px; sniper dorado → (224,200,184) ±844; SMG dorado → (112,168,224)
±844. Colores llegan remapeados por RLSW, se comparan clusters.

## 2026-12-16 — B-F113 v0.1.0 (mejor racha en el banner de fin de ronda)

**Qué:** el banner de cierre de ronda muestra "MEJOR RACHA %d" junto a
la precisión: nuevo campo max_racha en Juego, inicializado a 0 en los
dos resets y actualizado en la lógica de racha B-F96
(max_racha = max(max_racha, racha) en cada baja). Racha = bajas
encadenadas en menos de 1 s.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings + ASan/UBSan
limpio. Verificación por captura A/B del banner (FPS_RONDA=1, f40,
stash y rebuild): la banda bajo RONDA SUPERADA gana +81 px del tono HUD
y el solape +299 con el cambio, PRECISION intacta (+0). El tracking de
max_racha se verifica por inspección (2 líneas, máximo trivial): en el
escenario determinista no hay dos bajas encadenadas < 1 s que lo
ejerciten.

## 2026-12-16 — B-F3 + B-F4 (ADS y HUD estilo CS)

**B-F3:** ADS con transición 0..1 por arma (pistola 8/s, rifle 7/s, SMG 9/s,
sniper 4/s), FOV objetivo por arma (sniper 18°, rifle 55°, resto 60°),
spread multiplicado (sniper ×0.05 en ADS pleno), viewmodel que centra al
apuntar. Checks 23-25.

**B-F4:** HUD estilo CS 1.6: crosshair dinámico (hueco = spread real del
núcleo ×2600 px/rad), vida+armadura con daño de caída (>12 m/s de impacto,
armadura absorbe 50%), munición/reserva, marcador de kills, nombre de arma y
estado de recarga. Checks 26-28 (daño de caída, caída inocua, kills).

**Oráculo:** 28 checks VERDE + golden byte a byte + ASan/UBSan limpio +
0 warnings. Captura FPS_SHOT con HUD completo verificada por muestreo
(HP/ARMOR 383, AMMO 288, KILLS 91, crosshair 56 muestras).

**Fricción de entorno (errores-vividos candidato):** TakeScreenshot de
raylib+RLSW exporta el framebuffer volteado verticalmente; la verificación
visual por muestreo debe invertir Y (probado con programa aislado).

**Hueco de motor (pedido menor en vuelo):** ginput no tiene fuente "ratón"
(ejes dx/dy); el delta se lee directo en la demo mientras llega.

## 2026-12-16 — B-F2 v0.2.0 (armas hitscan)

**Qué:** 5 armas (pistola semi 34 dmg/5 Hz, rifle auto 36/10 Hz, SMG auto
26/12.5 Hz, sniper 115/0.8 Hz, cuchillo melee 55/2.2 m) con: spread por
movimiento/aire (LCG determinista propio), patrón de retroceso por arma con
recuperación de vista, recarga con reserva, cambio de arma con cooldown de
saque, hitscan con slab test contra mapa y blancos, galería de 4 blancos con
HP. Demo: trazadoras/sparks por ttl, fogonazo, viewmodel low-poly por arma,
script determinista de captura (FPS_SHOT dispara ráfaga a la galería).

**Oráculo:** 22 checks VERDE (B-F1 12 + B-F2 10: cadencia semi/auto,
recarga, hitscan contra cara con normal, daño/muerte, alcance melee,
retroceso+recuperación, spread por movimiento, determinismo del combate
memcmp ×2) + golden byte a byte + ASan/UBSan limpio + 0 warnings.

**Evidencia visual:** FPS_SHOT frame 40 bajo Xvfb+RLSW: blancos rojos
(249 muestras), cajas madera, HUD lime, viewmodel gris (muestreo RGB).

**Correcciones internas:** FpsInput.cambiar_arma explícito (memset-safe);
convención forward = (-sin yaw, -cos yaw) documentada; cooldown de saque
0.35 s cuantizado por float (documentado en el check de cadencia).

**Pendiente del buzón:** gphys-3D (sin ack aún); camera target dinámico.

## 2026-12-16 — B-F1 v0.1.0 (jugador FPS sobre gmotor)

**Qué:** núcleo headless determinista (jugador 1ª persona: caminar 4.6,
correr 7.0, agachar 2.5 m/s, salto 6.4, gravedad 19.6, agachar suavizado de
ojos, step-up ≤0.55 m), colisión AABB 3D por stub local, capa raylib con
estética CS 1.6 (colores planos, sin postfx) corriendo sobre la fachada
gmotor con LOOP REEMPLAZABLE (host manda WindowShouldClose + GM_Tick/GM_Draw:
demo de G2). Mapa por código: suelo 40x40, muros, cajas de cover apiladas,
torre con escalones.

**Oráculo:** tests/test_fps_core.c 12 checks VERDE (velocidades de crucero,
sprint/crouch, salto+aterrizaje, bloqueo en X, step-up, fricción, yaw,
pitch acotado, interp alpha, levantarse bloqueado bajo tapa, determinismo
memcmp ×2 runs) + golden espejo byte a byte (tests/golden/fps_trace.golden,
491 bytes) + ASan/UBSan limpio + 0 warnings.

**Evidencia visual:** captura determinista FPS_SHOT=/tmp/fps_b1.png:120 bajo
Xvfb+RLSW: cielo (110,140,157), suelo arena (150,130,110), bloques grises y
HUD lime verificados por muestreo de píxeles.

**Huecos del motor → pedidos por buzón (broadcast, ack pendiente):**
1. gphys-3D: colisión AABB 3D + raycast 3D → STUB local
   stubs/fps_collide3d_stub.c (marcado `STUB: espera gphys-3D`).
2. camera: target dinámico por toma 3D (free-look); hoy la demo copia la
   pose del núcleo al Camera3D (patrón RLC_Apply3D).

**Siguiente:** B-F2 armas hitscan (pistola, rifle, SMG, sniper, cuchillo)
sobre raycast del stub; ADS (B-F3) y HUD (B-F4) después.

## 2026-12-16 — B-F5 v0.1.0 (viewmodel AK-103, asset Sketchfab)

**Qué:** el rifle del viewmodel deja de ser una caja low-poly y pasa a ser el
modelo AK-103 "game-ready" de Sketchfab (61 mallas, ~12.5k tris), cargado vía
el stub gassets-GLB (`stubs/fps_glb_stub.c`), normalizado (centrado + 0.75 m
de largo) hornéando los vértices, y anclado a la cámara con giro de muñeca
(0.55 rad) para mostrar el costado. El resto de armas conserva la caja
low-poly. Fogonazo en la boca al disparar.

**Oráculo:** tests/test_fps_core.c 28 checks VERDE + golden espejo byte a byte
(491 bytes) + ASan/UBSan limpio + 0 warnings. Captura determinista
FPS_SHOT=/tmp/fps_b5.png:40: el AK visible abajo-derecha (paleta metal
70,70,75 / madera 92,64,42 / pieza oscura 55,58,62; RLSW no decodifica las
textures embebidas del GLB).

**Fricción RLSW documentada (costó la jornada):**
1. RLSW ignora la matriz por-draw de `DrawMesh`: el arma se hornea por
   fotograma en espacio-mundo sobre mallas de trabajo propias y se dibuja con
   matriz identidad (`DrawModel` con transform también es sabloso).
2. RLSW no decodifica las imágenes embebidas del GLB ("IMAGE: Data format not
   supported"): textures vacías; se anula el mapa (`texture.id = 0`) y se
   aplica paleta determinista por material.
3. Polígonos gigantes que cruzan el plano de la cámara corrompen el z-buffer
   del software renderer: el suelo va troceado en baldosas 5x5.

**Asset:** `assets/ak103.glb` (NO versionado, ~10 MB). Descarga reproducible:
`assets/download.sh` (token del cuartel, nunca impreso). Atribución en
`CREDITS.md` raíz (uid 21b2e86d257246639ce187b904d124c8, CC Attribution).

**Siguiente:** B-F6 granadas (arco físico + daño por área; extender el pedido
gphys-3D con proyectiles balísticos o stub local).

## 2026-12-16 — B-F6 v0.1.0 (granadas: arco, rebote y daño por área)

**Qué:** G lanza una granada (reserva 3, cooldown 0.8 s) desde los ojos en la
dirección de la vista (16 m/s + impulso vertical 4 + 50% de la velocidad del
jugador). Núcleo headless determinista en `src/fps_grenade.c`: gravedad
19.6, rebote AABB eje por eje con restitución 0.45 (los otros dos ejes deben
estar estrictamente dentro del AABB expandido, para no "resolverse" contra
las caras laterales al apoyarse), mecha 1.8 s y explosión con daño lineal
hasta 5 m (90 a bocajarro) sobre blancos y jugador; la armadura absorbe 50%,
como el daño de caída. Matar por explosión suma al marcador. Render: cube
oliva en vuelo + destello de explosión vía el sistema de efectos.
STUB: espera gphys-3D (proyectiles balísticos) — la integración vive en el
núcleo mientras el módulo no aterrice.

**Oráculo:** 39 checks VERDE (nuevos: avance del arco, reserva/cooldown,
no penetración del suelo, rebote, mecha, caída de daño con la distancia,
fuera de radio sin daño, autodaño con armadura, determinismo memcmp de dos
carreras) + golden espejo byte a byte intacto (491 bytes) + ASan/UBSan
limpio + 0 warnings. Captura FPS_SHOT=/tmp/fps_g20.png:20: granada oliva
(60,70,40) en vuelo en el centro de la pantalla.

**Bug cazado en el oráculo:** la primera versión del rebote teletransportaba
la granada a la cara lateral del suelo (20.09 m) al descansar sobre él: el
punto queda dentro del AABB expandido y los pases X/Z lo resolvían contra
esas caras. Fix: eje en contacto (≤0) + otros dos ejes estrictamente dentro.

**Siguiente:** pulido y respaldo (lean, bots con `modules/ai`) o más armas;
pedido gphys-3D sigue abierto (ahora también para proyectiles balísticos).

## 2026-12-16 — B-F7 v0.1.0 (escopeta y LMG: perdigones y patrones por arma)

**Qué:** dos armas nuevas. ESCOPETA (tecla 6): 8 perdigones de 12 de daño con
cono determinista (cada perdigón con su muestra LCG propia, daño acumulado en
un solo evento), cadencia 1.1/s, cargador 8 + reserva 32, alcance 30 m,
recarga 3.5 s. LMG (tecla 7): automática 12.5 balas/s, 30 de daño, cargador
100 + reserva 200, patrón de retroceso de 6 pasos con sway lateral y
recuperación 1.4 rad/s. El campo `perdigones` de `FpsWeaponDef` es aditivo
(0 = 1 bala), así que las armas previas no cambian. Hitscan de `disparar()`
reescrito como bucle de perdigones: raycast + slab test por perdigón, el
evento lleva el punto más cercano, el primer blanco y el daño total.

**Oráculo:** 57 checks VERDE (nuevos: bocajarro ≥60 a 3 m, sacar arma no
dispara, gasta cartuchos, a 25 m dispersa y hace menos daño, LMG sale con
100, dispara en automático, el patrón empuja el pitch) + golden espejo byte
a byte intacto (491 bytes) + ASan/UBSan limpio + 0 warnings. Capturas
FPS_SHOT con FPS_ARMA=esc|lmg: el viewmodel muestra el tinte por arma
(escopeta marrón 80,62,45; LMG gris-verde 58,60,55; 9628 píxeles
diferencian ambas capturas).

**Dos lecciones del oráculo:** (1) al reescribir el bucle de perdigones se
perdió la normal de pared del evento (el raycast de un perdigón que no toca
blanco deja normal {0,0,0} si no se copia `rh.normal`); un check preexistente
de B-F2 lo cazó al instante — el oráculo vale su precio. (2) el edge-detect
de disparo + cooldown de sacar arma (0.35 s) exige pulsar a impulsos en los
tests: con `fire` mantenido el arma no automática nunca dispara.

**Siguiente:** pulido/lean o bots con `modules/ai` si COORD lo ordena; el
pedido gphys-3D sigue abierto.

## 2026-12-16 — B-F8 v0.1.0 (lean/bordeo: asomarse sin exponer el cuerpo)

**Qué:** Q/E inclinan la cabeza sin mover el cuerpo (estilo CS). Núcleo:
`FpsInput.lean` (-1/0/+1 mantenido) y `FpsPlayer.lean` (-1..1) que avanza a
FPS_LEAN_VEL (5/s) hacia el objetivo y vuelve a 0 al soltar; interpolado para
el render (`fps_player_render_lean`). El disparo nace de los ojos
desplazados: origen = ojos + right(yaw) · FPS_LEAN_DIST (0.40 m) · lean, así
que se puede disparar desde cover sin cruzar la línea central. Render: la
cámara se coloca en los ojos desplazados y rueda FPS_LEAN_TILT (tan 10°) ·
lean alrededor del eje de vista (up = right·tilt + up).

**Oráculo:** 62 checks VERDE (nuevos: lean llega a plena inclinación, vuelve
a cero al soltar, el interpolado sigue al núcleo, y el borde real — un muro
fino tapa el blanco de frente, hp 100; inclinado a la derecha y pulsando,
el disparo entra y baja hp) + golden espejo byte a byte intacto (491 bytes)
+ ASan/UBSan limpio + 0 warnings. Capturas FPS_SHOT con FPS_LEAN=d/i:
86005 de 256000 píxeles muestreados cambian entre recto e inclinado (ojos +
roll).

**Nota:** el lean no colisiona la cabeza contra el mapa (solo mueve el
origen de disparo); el caso "asomarse dentro de una pared" queda para el
pulido o para gphys-3D.

## 2026-12-16 — B-F9 v0.1.0 (pulido de cámara: head-bob, FOV y shake)

**Qué:** tres capas de pulido visual. Head-bob (núcleo, determinista):
`bob_phase` avanza FPS_BOB_RATE (5.5 rad/m) por la velocidad horizontal solo
en suelo, y `bob_amp` se suaviza (FPS_BOB_LERP 8/s) hacia velocidad/WALK con
techo 1.5 — el render lo aplica como offset vertical
sin(fase)·FPS_BOB_AMP (0.035 m) interpolado. Kick de FOV al correr: +8°
suavizados mientras sprint en suelo. Screen-shake al recibir daño: 0.30 s de
offset senoidal determinista por fotograma (sin GetTime, para que las
capturas FPS_SHOT sigan siendo reproducibles).

**Oráculo:** 66 checks VERDE (nuevos: caminar avanza fase y levanta
amplitud, quieto la fase no avanza y la amplitud se apaga; la comparación de
fase exige esperar a que la fricción mate el deslizamiento residual) +
golden espejo byte a byte intacto (491 bytes) + ASan/UBSan limpio + 0
warnings. Capturas con FPS_MOVE=1: la vista caminando difiere de la quieta
(36644 px muestreados) y oscila entre fotogramas 30 y 33 (46723 px).

## 2026-12-16 — B-F10 v0.1.0 (sonidos procedurales sin assets)

**Qué:** tres sonidos sintetizados en el propio demo (LCG determinista,
22050 Hz mono 16-bit, sin ficheros): disparo (ruido con decaimiento
exp(−60t) + golpe grave de 70 Hz), recarga (dos clics a 30 y 100 ms) y
explosión (ruido promediado en ventana de 48 muestras, retumbo
exp(−5t)). Se generan en `snd_init()` solo si hay dispositivo de audio; en
modo captura FPS_SHOT no se toca audio, y sin dispositivo la demo degrada
en silencio (probado: sin /dev/audio corre y sale limpio). Disparo suena
con el evento del hitscan, recarga con la transición 0→recargando y
explosión con el flag de la granada.

**Oráculo:** 66 checks VERDE + golden espejo byte a byte intacto (491
bytes) + ASan/UBSan limpio + 0 warnings. Smoke test interactivo y de
captura tras el cambio: demo corre y sale 0, captura FPS_SHOT íntegra. El
audio no entra al núcleo headless: no hay estado de sonido en el oráculo
por diseño.

## 2026-12-16 — B-F11 v0.1.0 (bots enemigos — STUB: espera ai 3D)

**Qué:** bots enemigos mínimos y deterministas en `src/fps_bots.c` (STUB
marcado: espera integración de `modules/ai`, pedido enviado por buzón al
COORD — su núcleo hoy es steering en plano 2D). Los bots viven como
`FpsTarget` en `FpsRango` (targets[n_estaticos..count)), así el hitscan del
jugador, los kills y el daño de granada los alcanzan gratis. IA por
prioridades: sin línea de vista patrulla 4 waypoints (2.2 m/s); con vista a
< 22 m persigue a 3 m/s y dispara cada 1.1 s — jitter determinista del
rng_bots del rango, slab test contra el AABB del jugador, la pared puede
salvar (raycast antes del daño) — daño 10 con armadura 50%, como la
granada. Movimiento con colisión eje por eje contra el mapa (revertir si el
AABB choca). El demo spawnea 2.

**Oráculo:** 76 checks VERDE (nuevos: spawn, bots vivos tras los estáticos,
patrulla se mueve sin vista, no se mete en paredes, bot con vista hiere al
jugador en 10 s pero no lo mata, determinismo de dos carreras con misma
vida final, y el jugador lo mata a tiros por ser un target del hitscan) +
golden espejo byte a byte intacto (491 bytes) + ASan/UBSan limpio + 0
warnings. Smoke: demo y captura FPS_SHOT corren y salen 0.

**Nota de diseño:** el estado de IA (cooldowns, waypoint) es estático en el
stub con reset explícito (`fps_bots_reset`) — suficiente para el árbitro;
la versión de módulo traerá estado por agente.

## 2026-12-16 — B-F12 v0.1.0 (hitmarker + indicador de dirección de daño)

**Qué:** feedback de combate en `demo_fps.c` (capa demo, núcleo intacto):
hitmarker en X sobre la cruz (blanco al herir, rojo al matar, ttl 0.25 s,
se alimenta del evento del hitscan existente) e indicador de dirección de
daño (wedge rojo con alpha decreciente, ttl 1 s, fuente = bot vivo más
cercano con línea de vista, ángulo relativo via `atan2(cross, dot)` con el
yaw de la cámara).

**Oráculo:** 76 checks VERDE (sin cambios: el núcleo no se tocó) + golden
espejo byte a byte intacto (491 bytes) + ASan/UBSan limpio + 0 warnings.
Verificación visual por captura FPS_SHOT: hitmarker ausente en f20 (sin
disparar) y presente en f35 (84 px blancos en la zona de la cruz); wedge
rojo presente en f491-f492 (355 px en x583-617, y449-475, abajo-derecha
hacia el bot que dispara) y ausente antes del primer impacto.

**Hueco RLSW-2D descubierto (pedido por buzón al COORD):** el backend
software rasteriza los primitivos 2D con Y invertida (screen = wh − y_draw)
y con canal R/B intercambiado en el PNG de captura. Detalles medidos:

- Quads y líneas: `DrawRectangle(300,200,100,30)` aparece en y570-600;
  `DrawLineEx(600,350)` en y449-450. El HUD preexistente "se veía bien"
  porque la cruz es simétrica respecto al centro y los textos se
  verificaron sin posición estricta.
- Triángulos: además del flip, el rasterizador solo dibuja shoelace
  negativo en coords de dibujo; con coords originales el wedge exige el
  orden `DrawTriangle(p1, p2, p3)` (raylib original pide p1,p3,p2). Con
  pre-flip manual + p1,p3,p2 también se dibuja, pero en la posición
  espejada.
- Solución aplicada: pre-flip manual (`yf = wh`) en los vértices del
  hitmarker (líneas) y coords originales con orden p1,p2,p3 en el wedge.
- El PNG de captura guarda los canales intercambiados: un rect rojo
  (255,0,0) se lee (0,0,255) en el PNG. Las verificaciones por color deben
  ser channel-agnósticas.

**Lección de verificación:** el mapeo frame→tiempo de los bots depende del
pacing real (no hay lock de frames en la lógica de IA), así que el frame
del primer impacto varía entre ejecuciones: una captura de un único frame
puede no coincidir con el DBG de otra. Y `strings`/grep sobre el binario
no sirve para verificar comentarios o cadenas < 4 chars; las probes de
verificación deben quedar fuera del código antes del commit.

## 2026-12-16 — B-F12+ auditoría HUD (workaround RLSW-2D aplicado a todo el texto)

**Qué:** tras medir el hueco RLSW-2D quedó claro que el texto del HUD
también se rasteriza con Y invertida (screen = wh − y_draw − size): la
vida, la armadura y la munición aparecían ARRIBA y KILLS ABAJO. Se añade
`hud_text()` en `demo_fps.c`, que recibe la Y de pantalla deseada y
pre-flippea (`y_draw = wh − y − size`); aplicado a los 8 textos del HUD
estilo CS 1.6 y al debug de posición, y `DrawFPS` reposicionado.

**Oráculo:** 76 checks VERDE + golden intacto + ASan/UBSan limpio + 0
warnings. Verificación visual por captura FPS_SHOT f120: vida/HP/ARMOR y
munición/nombre de arma en las bandas y719-778 (abajo), KILLS en y18-31
(arriba), y las bandas espejo superiores vacías.

## 2026-12-16 — B-F13 v0.1.0 (patrones de retroceso estilo CS)

**Qué:** patrones de spray por arma ampliados a estilo CS 1.6: el rifle
pasa de 6 a 12 pasos (subida sostenida los 6 primeros con pitch
0.010→0.020 rad, luego sway horizontal en 7 invertida con yaw
±0.014..0.018), la SMG de 4 a 8 (misma forma, magnitud menor) y el LMG de
6 a 10 (subida creciente hasta 0.024 rad con sway ±0.014..0.016). Se
amplía `FPS_MAX_PATRON` de 8 a 16. El comportamiento de recuperación y
reset de paso (al soltar el disparo o cambiar de arma) no cambia.

**Oráculo:** 80 checks VERDE (4 nuevos: patrón del rifle de 12 pasos con
subida sostenida, sway con cambios de signo tras la subida, y patrón largo
y creciente del LMG) + golden espejo byte a byte intacto (491 bytes: la
traza mide posición del jugador, no afectada por el patrón) + ASan/UBSan
limpio + 0 warnings. Smoke de captura FPS_SHOT OK.

## 2026-12-16 — B-F14 v0.1.0 (mira telescópica del sniper)

**Qué:** capa demo: con el sniper en ADS pleno (ads_progress > 0.95) se
oculta el viewmodel y la cruz, y se dibuja un overlay negro con aro
circular abierto (r = 0.32·h) y retícula de líneas finas en cruz, usando
`hud_rect()` (pre-flip RLSW). Sensibilidad del ratón reducida a 25% con
el sniper apuntado > 50% de transición. El script de captura gana
`FPS_ARMA=sniper` y `FPS_ADS=1`.

**Oráculo:** 80 checks VERDE (capa demo, núcleo intacto) + golden
intacto + ASan/UBSan limpio + 0 warnings. Verificación visual por
captura FPS_SHOT f200: con ADS los bordes y bandas superiores/inferiores
negros (8,10,8), interior del aro con mundo visible y retícula negra en
cruz; sin ADS la pantalla íntegra sin overlay. Durante el desarrollo el
EndMode3D quedó fuera del if del viewmodel y RLSW segfaulteó (Begin sin
End al apuntar) — corregido y documentado como trampa.

## 2026-12-16 — B-F15 v0.1.0 (kill feed)

**Qué:** avisos de baja en el HUD (capa demo): anillo de 4 entradas bajo el
marcador KILLS, cada una con ttl 2.5 s y fundido en el último medio segundo.
La baja se detecta por transición vivo→muerto de cualquier target del rango
(estáticos: "BLANCO n DERRIBADO"; bots: "BOT-n ELIMINADO"), cubriendo
hitscan y granadas por igual. Texto pre-flippeado con `hud_text()`.

**Oráculo:** 80 checks VERDE (capa demo, núcleo intacto) + golden intacto +
ASan/UBSan limpio + 0 warnings. Verificación visual por captura FPS_SHOT
f90: texto del feed en y43-52 bajo el marcador tras derribar el primer
blanco de la galería.

## 2026-12-16 — B-F16 v0.1.0 (radar estilo CS 1.6)

**Qué:** radar en la esquina superior izquierda (capa demo): disco oscuro
translúcido de r=80 px con aro, blip central del jugador y un blip por
target vivo (verde para estáticos, rojo para bots), con posición relativa
rotada por el yaw de la cámara (adelante = arriba) y escala 80 px = 25 m;
blips fuera de rango recortados. Todos los círculos pre-flippeados
(rcy_draw = wh − rcy) por el hueco RLSW-2D.

**Oráculo:** 80 checks VERDE (capa demo, núcleo intacto) + golden intacto +
ASan/UBSan limpio + 0 warnings. Verificación visual por captura FPS_SHOT
f35: fondo oscuro solo dentro del disco (fuera, cielo), blip del jugador en
el centro y blips verdes de la galería en la mitad superior (frente=arriba)
a escala correcta.

## 2026-12-16 — B-F17 v0.1.0 (precisión al agacharse, estilo CS)

**Qué:** en `fps_spread_total` (núcleo): agachado y en el suelo el cono de
spread se multiplica por 0.6 (en el aire no aplica). Complementa el ADS y
da valor táctico al agachado ya existente del movimiento.

**Oráculo:** 81 checks VERDE (1 nuevo: agachado en suelo cierra el cono
respecto al parado, dentro del factor 0.6) + golden espejo intacto +
ASan/UBSan limpio + 0 warnings.

## 2026-12-16 — B-F18 v0.1.0 (pisadas procedurales)

**Qué:** cuarto sonido sintetizado (tipo 3 en `snd_wave`: ruido promediado
en ventana de 9 muestras con decaimiento exp(−55t), 60 ms) y pisadas
ligadas al head-bob: cada cruce de fase π del bob con bob_amp > 0.2 y el
jugador en el suelo dispara un paso, con volumen por estado (agachado
0.25, andar 0.5, sprint 0.9). Como B-F10: sin dispositivo de audio degrada
en silencio y el modo captura no toca audio. Se inicializan explícitamente
los campos del kill feed en el load.

**Oráculo:** 81 checks VERDE (capa demo) + golden intacto + ASan/UBSan
limpio + 0 warnings. Smoke: captura FPS_SHOT OK y demo normal 8 s sin
crash sin dispositivo de audio.

## 2026-12-16 — B-F19 v0.1.0 (tick de confirmación de impacto)

**Qué:** quinto sonido sintetizado (tipo 4: seno de 1150 Hz con decaimiento
exp(−140t), 30 ms) que suena al acertar cualquier blanco, con volumen 1.0
si el golpe fue kill y 0.6 si solo hirió. Refuerza el hitmarker de B-F12
con feedback auditivo. Misma política de degradación que B-F10/B-F18.

**Oráculo:** 81 checks VERDE (capa demo) + golden intacto + ASan/UBSan
limpio + 0 warnings. Smoke: captura FPS_SHOT OK y demo normal 8 s sin
crash sin dispositivo de audio.

## 2026-12-16 — B-F20 v0.1.0 (reacción de bots al daño)

**Qué:** en el stub de bots: nueva API `fps_bots_alerta(r, blanco_id)` — el
bot herido por hitscan entra en persecución durante 5 s aunque pierda la
línea de vista (acumula `alerta` en su IA y la persigue con colisión y
raycast de disparo intactos); expirada la alerta vuelve a patrullar. El
demo la invoca al herir a un bot. El daño de granada no dispara alerta
(la granada no reporta blanco_id) — pendiente del módulo ai.

**Oráculo:** 84 checks VERDE (3 nuevos: con muro entre bot y jugador, el
bot alertado cierra distancia más que el patrullero de control, cierra al
menos ~1.3 m en 2 s, y en 10 s nunca se pega al jugador — la alerta
expira) + golden espejo intacto + ASan/UBSan limpio + 0 warnings.

## 2026-12-16 — B-F21 v0.1.0 (la granada alerta a los bots)

**Qué:** capa demo: al explotar una granada, todos los bots vivos en el
doble del radio de daño (10 m) reciben `fps_bots_alerta` — la explosión
revela al jugador aunque no haya línea de vista. Reutiliza la mecánica de
B-F20 sin tocar el núcleo ni el stub.

**Oráculo:** 84 checks VERDE (capa demo; el comportamiento de la alerta ya
cubierto por los 3 checks de B-F20) + golden intacto + ASan/UBSan limpio +
0 warnings. Smoke: captura FPS_SHOT OK y demo normal sin crash.

## 2026-12-16 — B-F22 v0.1.0 (ronda: cronómetro y estado)

**Qué:** capa demo: cronómetro arriba-centro (mientras la ronda está viva),
banner "RONDA SUPERADA" al caer todos los targets (estáticos + bots) y
"HAS CAIDO" en rojo si muere el jugador; el reloj se congela al terminar.
Captura determinista del banner vía env `FPS_RONDA` (pre-mata los targets
al cargar, como FPS_ARMA/FPS_ADS).

**Oráculo:** 84 checks VERDE (capa demo, núcleo intacto) + golden intacto +
ASan/UBSan limpio + 0 warnings. Verificación visual por captura FPS_SHOT
f120: cronómetro en ambas capturas, banner solo con FPS_RONDA (24 filas de
texto en y317-340, ausente en la captura normal).

## 2026-12-16 — B-F23 v0.1.0 (documentación al día)

**Qué:** README actualizado: tabla de unidades B-F7..B-F22, controles
completos (ADS/scope, agachado y spread, granada y alerta) y los seis envs
de captura determinista; hueco RLSW-2D añadido a la lista de huecos del
motor con referencia al workaround.

## 2026-12-16 — B-F24 v0.1.0 (kick visual del viewmodel)

**Qué:** retroceso visual del arma al disparar: `vm_kick` en Juego se pone a
1.0 en `ev.golpe` y decae a 8/s; la base del viewmodel retrocede
`adelante -= 0.09 * vm_kick`. Estilo CS: el arma "empuja" hacia el jugador
un instante y vuelve.

**Oráculo:** 84 checks VERDE (capa demo, núcleo intacto) + golden intacto +
ASan/UBSan limpio + 0 warnings. Verificación por DBG temporal (quitado antes
del commit): f31 kick=0.000/adelante=0.550 (reposo) → f32 kick=0.867/
adelante=0.472 (disparo) → f34 decayendo (0.600/0.496).

## 2026-12-16 — B-F25 v0.1.0 (sonido de cambio de arma)

**Qué:** clac metálico doble (synth tipo 5: senos 780/520 Hz con envolventes
en t=12ms y t=55ms, 110 ms) que suena cuando `combat.actual` cambia; patrón
`prev_arma` como el de recarga.

**Oráculo:** 84 checks VERDE (capa demo, núcleo intacto) + golden intacto +
ASan/UBSan limpio + 0 warnings.

## 2026-12-16 — B-F26 v0.1.0 (blip del radar parpadea si el bot está alertado)

**Qué:** nuevo accesor `fps_bots_alertado(r, id)` en el stub de bots (mapea
target→BotAI como `fps_bots_alerta`); el blip rojo de un bot alertado
desaparece en los buckets pares de frames ((g_frame/10)%2==0) → parpadeo
estilo CS que avisa de persecución activa.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura con alerta inyectada por DBG temporal
(quitado antes del commit): f45 oculto = 0 px rojos en el radar, f52
visible = 32 px (un blip de radio 3).

## 2026-12-16 — B-F27 v0.1.0 (sonido de disparo de los bots)

**Qué:** el stub de bots expone `fps_bots_ultimo_disparo()` (id del bot que
disparó en el último update, se consume al leer, -1 si nadie); el demo
reproduce el synth de disparo con volumen 0.35 y pitch 0.7 → más grave y
lejano que el disparo del jugador. Reset del flag en `fps_bots_reset`.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): con
alerta inyectada en f40, el bot id=4 dispara en el update siguiente.

## 2026-12-16 — B-F28 v0.1.0 (viñeta de daño y vida baja)

**Qué:** borde rojo de 46 px en los cuatro lados: alpha 0.65→0 en 0.5 s
cuando la vida cae (patrón `prev_vida`), y pulso senoidal (0.10–0.40,
6 rad/s) permanente con vida < 30. Dibujado con `hud_rect` (pre-flip RLSW).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura con caída de vida inyectada por DBG
temporal (quitado antes del commit): f20 sin daño = 0 px rojos en la franja
superior; f41 con daño = 1280 px (todo el ancho).

## 2026-12-16 — B-F29 v0.1.0 (sonido de rebote de la granada)

**Qué:** `FpsGranadas` gana `rebotes_pend`: el update de granadas cuenta un
rebote cuando la velocidad de un eje invierte signo con |v| > 0.2; el demo
reproduce un golpe seco grave (synth tipo 6: seno 170 Hz con decaimiento
70/s + chasquido, 60 ms) y consume el contador cada paso.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
granada del modo shot rebota en f44, f68, f78 y f82 (n=1 por paso).

## 2026-12-16 — B-F30 v0.1.0 (retroceso de cámara al disparar)

**Qué:** `cam_kick` en Juego (1.0 en `ev.golpe`, decae a 10/s); el render
suma `pitch += 0.018 * cam_kick` tras `fps_player_render_pose` → punch
visual de cámara que sube la mira un instante y vuelve (solo visual, no
afecta al hitscan). Comparte disparador con el kick del viewmodel (B-F24).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
f31 pitch=0.0000 → f32 pitch=0.0250 (kick=0.833) → f34 decayendo (0.0090).

## 2026-12-16 — B-F31 v0.1.0 (HUD de granadas restantes)

**Qué:** contador "G n" (reserva de granadas) sobre el nombre del arma,
abajo-derecha, mismo estilo HUD (16 px).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): la
reserva leída por el HUD pasa de 3 a 2 tras el lanzamiento automático del
modo shot (f6).

## 2026-12-16 — B-F32 v0.1.0 (sonido de salto y aterrizaje)

**Qué:** synth tipo 7 (golpe sordo doble: 110 Hz + 85 Hz a t=40 ms, 80 ms);
al despegar suena con pitch 1.5 y volumen 0.35, al aterrizar con pitch 0.9
y volumen 0.8. Disparado por el borde de `player.grounded` (patrón prev).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): con
salto inyectado en f30, despegue en f31 y aterrizaje en f69 (ambos bordes
detectados).

## 2026-12-16 — B-F33 v0.1.0 (recarga automática con cargador vacío)

**Qué:** si se mantiene fire con `municion == 0`, `reserva > 0`, sin recarga
en curso y arma no melee, el demo fuerza `input.reload` (estilo CS).
Respeta el edge-detector de recarga del núcleo.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): con
el fuego continuo del modo shot, la recarga arranca sola en f236 con
municion=0 (sin pulsar R).

## 2026-12-16 — B-F34 v0.1.0 (click de arma vacía)

**Qué:** fire en seco (edge de fire con `municion == 0`, arma no melee, sin
recarga en curso) reproduce el clac de cambio con pitch 1.4 y volumen 0.5.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): con
`municion` forzada a 0 en el edge de fire del modo shot, el click dispara
en f32.

## 2026-12-16 — B-F35 v0.1.0 (sonido propio del cuchillo)

**Qué:** synth tipo 8 (silbido de swing con barrido 900→3400 Hz + thock
grave a t=45 ms, 90 ms); `ev.golpe` con arma melee reproduce el cuchillo en
vez del disparo. FPS_ARMA gana `c` (cuchillo) para capturas deterministas.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): con
FPS_ARMA=cuchillo, f32 → melee=1 y rama del cuchillo disparada.

## 2026-12-16 — B-F36 v0.1.0 (crosshair oculto con el cuchillo)

**Qué:** el crosshair dinámico no se dibuja con el arma melee (ya se ocultaba
con el scope del sniper): estilo CS, el cuchillo apunta sin cruz.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT f40: rifle = 56 px verdes de
cruz en el centro; FPS_ARMA=cuchillo = 0 px.

## 2026-12-16 — B-F37 v0.1.0 (destello de pantalla por explosión)

**Qué:** si la granada explota a < 15 m del jugador, la pantalla destella
blanco (alpha 200→0 en 0.25 s, `hud_rect` a pantalla completa).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): la
granada del modo shot explota en f114 a dist²=849 (>225 → sin destello,
umbral correcto); con ttl forzado por DBG, el brillo medio del centro pasa
de 114.6 (f100) a 211.8 (f116).

## 2026-12-16 — B-F38 v0.1.0 (casquillos eyectados)

**Qué:** `Efecto` gana `vel`; cada disparo (no melee) eyecta un casquillo
dorado alargado (0.03×0.03×0.08) desde el costado del arma con velocidad
lateral 1.8 m/s + vertical 2.2 m/s y gravedad 9.8; ttl 0.08 s del efecto
de impacto. Los impactos siguen siendo cubos estáticos (vel = 0).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
1 casquillo con velocidad activo en f33 (primer disparo del modo shot en
f32); captura f33 muestra latón en escena (f20 no).

## 2026-12-16 — B-F39 v0.1.0 (cifra de vida parpadea con vida baja)

**Qué:** con vida ≤ 30 la cifra de HP pasa de rojo fijo a pulso senoidal
(alpha 45–255, 8 rad/s); con vida > 30 sigue en color HUD normal.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings (comportamiento visual; el color ya era rojo, el pulso es el
mismo patrón senoidal verificado en B-F28).

## 2026-12-16 — B-F40 v0.1.0 (smoke de la explosión)

**Qué:** `efecto_push_ttl` generaliza el push de efectos (ttl y smoke); la
explosión genera 6 cubos grises (offsets deterministas, ttl 1.4 s) que
crecen de 0.25 a 0.75 m y se apagan (alpha 150→0).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT: f120 (explosión en f114) =
píxeles grises neutrales en escena; f60 (pre-explosión) = 0.

## 2026-12-16 — B-F41 v0.1.0 (gruñido de dolor al recibir daño)

**Qué:** synth tipo 9 (dos golpes graves: 95 Hz con decaimiento 30/s y
75 Hz a t=70 ms, 140 ms) que suena junto a la viñeta cuando la vida cae
(mismo borde `prev_vida` de B-F28).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings (disparador compartido con la viñeta, verificado por captura en
B-F28).

## 2026-12-16 — B-F42 v0.1.0 (peso del arma en la velocidad)

**Qué:** `FpsInput` gana `vel_mult` (0 = 1.0); el clamp de velocidad máxima
del núcleo lo escala. El demo fija 1.1 cuchillo, 0.85 LMG, 0.92 sniper,
1.0 resto. El multiplicador sobre `move_*` no bastaba: el clamp del núcleo
saturaba la velocidad y lo anulaba.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
desplazamiento f15→f25 con FPS_MOVE: rifle Δz=0.727, LMG Δz=0.618
(≈ 0.85 ×, exacto al multiplicador).

## 2026-12-16 — B-F43 v0.1.0 (apuntar frena)

**Qué:** el multiplicador de velocidad de B-F42 se escala con
`1 - 0.4 * ads_progress`: en ADS pleno se camina un 40% más lento,
transicional en entremedio.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
desplazamiento f15→f25 con FPS_MOVE: sin ADS Δz=0.727; con FPS_ADS
(ads=1.00) Δz=0.437 = 0.6 × exacto.

## 2026-12-16 — B-F44 v0.1.0 (pisadas audibles de los bots)

**Qué:** cada bot vivo que se mueve emite pisadas (synth de paso con pitch
0.8) cada 0.42 s; volumen lineal 0.7×(1−dist/16) dentro de 16 m, silencio
fuera. Estado por bot en Juego (bot_paso_t/bot_prev_*).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit): los
dos bots patrullando disparan pasos cada 26 frames (=0.42 s) con dist>16 →
vol=0 (gating correcto); la fórmula de volumen es la misma lineal
verificada en los demás sonidos.

## 2026-12-16 — B-F45 v0.1.0 (blip de granadas en el radar)

**Qué:** las granadas en vuelo aparecen como blips amarillos (radio 2,
misma proyección relativa al yaw que los targets) dentro del radar.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT: f20 (granada lanzada en f6)
= 12 px amarillos en el radar; f5 (pre-lanzamiento) = 0.

## 2026-12-16 — B-F46 v0.1.0 (disparo de bot atenuado por distancia)

**Qué:** el disparo del bot (B-F27) ya no es volumen fijo 0.35: escala
lineal 0.55×(1−dist/40)+0.05 dentro de 40 m, silencio fuera; pitch 0.7
igual (más grave que el jugador).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings (misma fórmula lineal de atenuación verificada en pisadas
B-F44; el disparo del bot se dispara, verificado por DBG en B-F27).

## 2026-12-16 — B-F47 v0.1.0 (barra de progreso de recarga)

**Qué:** bajo el nombre del arma, barra de 110×6 px que se llena con
`1 - recargando/recarga` (verde sobre pista blanca tenue) mientras dura la
recarga.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT: f250 (auto-recarga en f236)
= 736 px de barra verde en su zona; f200 (pre-recarga) = 47 px de fondo.

## 2026-12-16 — B-F48 v0.1.0 (clac al terminar la recarga)

**Qué:** el borde rec>0→rec<=0 del patrón de recarga cierra con el clac de
cambio (volumen 0.7, pitch 0.9) — el "chasquido del cargador puesto".

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings (borde complementario al inicio de recarga, verificado por DBG
en B-F33; el synth es el de B-F25).

## 2026-12-16 — B-F49 v0.1.0 (cooldown de granada en el HUD)

**Qué:** barra ámbar 40×4 px junto al contador "G n" que se vacía con
`granaderas.cd / FPS_GRANADA_CD` mientras el lanzamiento está en cooldown.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT: f8 (granada lanzada en f6)
= 152 px ámbar; f60 (cooldown agotado) = 0.

## 2026-12-16 — B-F50 v0.1.0 (balanceo de respiración con el scope)

**Qué:** con el sniper en scope pleno, el render añade sway senoidal a la
cámara: yaw 0.0022×sin(1.7t), pitch 0.0018×cos(1.3t) — solo visual, la
balística no cambia.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
sway activo con FPS_ARMA=s + FPS_ADS (yaw_sway=−0.00064 en f30, función
del tiempo).

## 2026-12-16 — B-F51 v0.1.0 (pausa con P)

**Qué:** `IsKeyPressed(KEY_P)` alterna `juego.pausa`; pausado, `fps_update`
pone input a cero y retorna antes de simular (ronda, bots y efectos
congelados) y el render muestra banner "PAUSA" centrado.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
con pausa inyectada en f30, `ronda_t` clavado en 0.500 y sin avance de
simulación en frames siguientes.

## 2026-12-16 — B-F52 v0.1.0 (whoosh al lanzar la granada)

**Qué:** nuevo synth tipo 10 (ruido pasa-bajos con envolvente senoidal de
240 ms) que suena solo cuando `fps_granada_lanzar` tiene éxito — no en
cooldown fallido ni con reserva vacía.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
whoosh disparado exactamente una vez en f6 (el lanzamiento del modo shot).

## 2026-12-16 — B-F53 v0.1.0 (verificación visual de la pausa)

**Qué:** doble captura FPS_SHOT (f20, pausa inyectada temporal en f5 vs
normal): 1078 px de diferencia en la zona del banner "PAUSA" y 0 en zona
de control — el render pausado muestra el banner y el mundo congelado.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Sin cambio de código en el commit (unidad de verificación;
la inyección temporal se quitó antes del commit).

## 2026-12-16 — B-F54 v0.1.0 (respawn de blancos de la galería)

**Qué:** cada blanco estático caído se levanta a los 4 s en su posición
original (`respawn_def` guardada al iniciar); la cuenta se congela si la
ronda cerró (ronda_ok/perdida) — la ronda ganada sigue siendo ganada.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
blanco 0 cae en f~55, `respawn_t` sube 0→4.00 s en 240 frames y revive
en f~295 con la ronda aún viva.

## 2026-12-16 — B-F55 v0.1.0 (agujeros de bala en paredes)

**Qué:** cada impacto de bala en pared (ev.blanco == false) añade un cubo
gris 0.05 con TTL 6 s en el punto de impacto, que se desvanece en sus
últimos 2 s; comparte la pila circular de MAX_EFECTOS.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
4 marcas creadas en z=−19.5, una por disparo desde f31; los impactos en
blanco no generan marca.

## 2026-12-16 — B-F56 v0.1.0 (reinicio de ronda con ESPACIO)

**Qué:** con la ronda cerrada (superada o perdida), ESPACIO llama a
`ronda_reset()` (extraída de `fps_load`): jugador, blancos, bots, armas,
granadas, efectos y cronómetro vuelven a cero.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
pre f30 ok=1/vivos0=0 → tras `ronda_reset` f31 ok=0 con blancos y bots
revivos; el disparo de f32 mató al blanco 0 revivido (punto z=−9.6).

## 2026-12-16 — B-F57 v0.1.0 (marcador con TAB)

**Qué:** mantener TAB muestra un panel oscuro centrado (320×158) con
cabecera "MARCADOR": kills, tiempo de ronda, armadura, blancos vivos y
granadas.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT (inyección temporal FPS_TAB,
quitada antes del commit): brillo medio de la zona 490-790×100-240 = 47.3
con panel vs 135.0 sin él.

## 2026-12-16 — B-F58 v0.1.0 (caminar sigiloso con ALT)

**Qué:** mantener ALT reduce el movimiento a la mitad (antes del peso del
arma de B-F42) y silencia las pisadas — caminar despacio sin delatarse.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
con sigilo move_z=0.50 y 0 pisadas en 200 frames; normal move_z=1.00
y 28 pisadas.

## 2026-12-16 — B-F59 v0.1.0 (charco de sangre al caer un blanco)

**Qué:** cada blanco que muere deja un disco oscuro 0.7×0.03 en el suelo
en su posición (TTL 8 s, se apaga en los últimos 2 s); comparte la pila
de MAX_EFECTOS con las marcas de B-F55.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
charco creado en f46 en (0,−10), la posición del blanco 0 caído.

## 2026-12-16 — B-F60 v0.1.0 (latido con vida baja)

**Qué:** con vida < 25, un synth lub-dub grave (tipo 11, dos golpes de
seno 58/50 Hz) suena cada 0.9 s a volumen 0.7; el contador se reinicia
al recuperar vida o morir.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
con vida inyectada a 15, latidos en f40/95/150/205 (cadencia 0.9 s).

## 2026-12-16 — B-F61 v0.1.0 (smoke del cañón al soltar la ráfaga)

**Qué:** al pasar el gatillo de presionado a solto con 3+ disparos
seguidos, la nube gris de B-F40 aparece en la boca del arma (0.6 m
delante del jugador); ráfagas cortas no humean.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
gatillo soltado en f70 → smoke exactamente ese frame con rafaga=38.

## 2026-12-16 — B-F62 v0.1.0 (munición baja parpadea)

**Qué:** con el cargador al 20% o menos, el contador "m | r" del HUD
parpadea en rojo a 2 Hz (fase de GetTime); armas sin cargador no aplican.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
con 5 balas inyectadas, rojo=1 en f16/f24 y rojo=0 en f32 (fase).

## 2026-12-16 — B-F63 v0.1.0 (pista de reinicio de ronda)

**Qué:** con la ronda cerrada, bajo "RONDA SUPERADA"/"HAS CAIDO" aparece
"ESPACIO: nueva ronda" — guía el reinicio añadido en B-F56.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT doble (con/sin FPS_RONDA):
959 px de diferencia en la zona del hint.

## 2026-12-16 — B-F64 v0.1.0 (crosshair rojo sobre blanco vivo)

**Qué:** prueba rayo-caja propia en la capa demo (`mira_sobre_blanco`,
rayo central vs AABB de cada blanco vivo, alcance 60 m): la cruz pasa de
verde a rojo cuando apunta a un blanco.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
sobre_blanco=1 en f10 y f50 (el rayo cruza los blancos 0 y 1 de la
galería).

## 2026-12-16 — B-F65 v0.1.0 (punch de cámara al recibir daño)

**Qué:** cada caída de vida levanta `cam_kick` a 0.6 (si no hay un punch
mayor activo) — el golpe recibido empuja la cámara además de encender la
viñeta y sonar el dolor.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
daño inyectado en f50 → cam_kick 0.6 decae a 0.267 en f52.

## 2026-12-16 — B-F66 v0.1.0 (verificación cruzada por arma)

**Qué:** barrido de las 4 armas del modo captura (escopeta, LMG, sniper,
cuchillo, f90): todas terminan rc=0 con PNG generado y ASan/UBSan limpio
bajo su FPS_ARMA — sin regresiones de render por arma.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
4/4 capturas rc=0 + ASan limpio × 4 armas.

## 2026-12-16 — B-F67 v0.1.0 (casquillos rebotan en el suelo)

**Qué:** el casquillo vive 1.2 s (antes 0.08, moría en el aire), rebota
en y=0.02 con restitución 0.4 y frenado 0.7 horizontal, y se desvanece
en sus últimos 0.3 s.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
rebotes en f80/87/94 (un casquillo por disparo, caída ~0.8 s).

## 2026-12-16 — B-F68 v0.1.0 (clink del casquillo al botar)

**Qué:** cada rebote de casquillo suena con un clink metálico corto
(tipo 12: senos 2400/3600 Hz, decaimiento 120), volumen 0.5 y pitch
determinista por índice de efecto.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
clinks en f80/87/94/101/108, uno por casquillo.

## 2026-12-16 — B-F69 v0.1.0 (feed de granada propia)

**Qué:** si la explosión cae a menos de 5 m del jugador, el kill feed
muestra "× TE HAS VOLADO" 2.5 s — la granada propia también deja marca.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
con boom reubicado sobre el jugador, feed en f114 ('× TE HAS VOLADO').

## 2026-12-16 — B-F70 v0.1.0 (ayuda de controles al inicio)

**Qué:** durante los primeros 5 s de ronda, tres líneas de controles
centradas abajo se desvanecen linealmente (alpha 180−36·t).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT doble: 3594 px de texto
en f20; ausente en f400 (ronda_t > 5 s).

## 2026-12-16 — B-F71 v0.1.0 (balanceo lateral del arma con strafe)

**Qué:** el viewmodel se desplaza 0.03·move_x en contra del strafe
(anulado progresivamente con ADS) — el arma "se queda atrás" al
desplazarse lateralmente.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
strafe inyectado en f40 → lado 0.280→0.250.

## 2026-12-16 — B-F72 v0.1.0 (jingle de victoria/derrota)

**Qué:** al cerrarse la ronda suena una vez un jingle: tres notas
ascendentes (523/659/784 Hz) al ganar, tono descendente (200→80 Hz)
al perder; el borde se detecta con `jingle_hecho` (reset en ronda_reset).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
victoria f2 (FPS_RONDA) y derrota f11 (jugador caído), una sola vez.

## 2026-12-16 — B-F73 v0.1.0 (cuenta atrás de la mecha en el HUD)

**Qué:** con una granada en vuelo, junto al contador "G n" aparece la
mecha restante en rojo con un decimal; desaparece al explotar.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por captura FPS_SHOT doble: 177 px saturados
en la zona en f20 (granada en vuelo); 0 en f130 (explotó en f114).

## 2026-12-16 — B-F74 v0.1.0 (ping de radar al disparar un bot)

**Qué:** cada disparo de bot deja 0.6 s un punto rojo en el borde del
radar, en la dirección relativa al tirador (se desvanece linealmente).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
pings en f224 y f291 hacia el bot 4 (mx=0.60, my=−0.80).

## 2026-12-16 — B-F75 v0.1.0 (estrés prolongado bajo ASan/UBSan)

**Qué:** binario del demo compilado con -fsanitize=address,undefined:
20 s de render libre (timeout, sin salida prematura) y 600 frames de
modo captura — 0 errores de ASan/UBSan en ambos.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Estrés: render libre 20 s rc=124 (timeout esperado) sin
ERROR; captura de 600 frames rc=0 sin ERROR, PNG generado.

## 2026-12-16 — B-F76 v0.1.0 (respiración del arma en reposo)

**Qué:** el viewmodel sube y baja ±0.012 con seno 1.8 rad/s cuando el
jugador está quieto (se anula con el head-bob del movimiento y con ADS).

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
`abajo` oscila 0.268→0.289 con bob=0.

## 2026-12-16 — B-F77 v0.1.0 (golpe sordo al caer un blanco)

**Qué:** cuando el golpe mata, además del charco suena el golpe sordo
del aterrizaje (tipo 7) a pitch 0.55 y volumen 0.8 — el "thud" del
cuerpo al caer; volumen y pitch se restauran al salir.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
caída disparada en f46 al matar al blanco 0.

## 2026-12-16 — B-F78 v0.1.0 (bloom de la cruz con el retroceso)

**Qué:** el hueco del crosshair se abre además 5 px por unidad de
`vm_kick` — el retroceso del disparo ensancha la cruz un instante,
encima del spread dinámico de B-F13.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
vm_kick 0.733→gap +3.7 px tras el disparo.

## 2026-12-16 — B-F79 v0.1.0 (auto-cambio a pistola con arma seca)

**Qué:** arma de fuego con cargador y reserva a 0 (y sin recarga en
curso) dispara el cambio automático a la pistola, como CS.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
rifle secado en f30 → arma actual 0 (pistola) en f32.

## 2026-12-16 — B-F80 v0.1.0 (quemadura de la explosión)

**Qué:** si la granada explota cerca del suelo (boom.y < 1), deja una
placa oscura 1.4×1.4 en el suelo (TTL 10 s, se apaga en los últimos
3 s) — cicatriz del combate.

**Oráculo:** 84 checks VERDE + golden intacto + ASan/UBSan limpio +
0 warnings. Verificación por DBG temporal (quitado antes del commit):
quemadura creada en f114 en (−1.2,−13.6), el punto de la explosión.

## 2026-12-16 — B-F81 v0.1.0 (determinismo re-verificado)

**Qué:** tres carreras consecutivas del oráculo producen salida
byte-idéntica (md5 51bbac40… ×3) — el núcleo sigue siendo determinista
tras 30 unidades de demo.

**Oráculo:** 84 checks VERDE + golden intacto × 3 carreras idénticas +
0 warnings + ASan/UBSan limpio.

## 2026-12-16 — B-F82 v0.1.0 (marcador de rondas W/L)

**Qué:** HUD muestra "W<n> L<n>" sobre el cronómetro. Cada ronda
cerrada suma a ganadas o perdidas; el marcador persiste entre
reinicios con ESPACIO porque ronda_reset() no lo toca — solo
fps_load() lo inicializa a 0.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): W=1 tras cerrar la ronda con FPS_RONDA y sigue W=1 en f200.

## 2026-12-16 — B-F83 v0.1.0 (recarga interrumpida)

**Qué:** cambiar de arma con la recarga a medias suena como blip
descendente (snd_wave tipo 15, barrido 600→300 Hz, 120 ms). La
detección es en la capa demo: si el arma que se deja tenía
recargando > 0 en el momento del cambio, suena la cancelación.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): recarga del rifle en marcha (rec=2.35 s restante), cambio a
pistola en f20 → cancelación detectada en f21.

## 2026-12-16 — B-F84 v0.1.0 (viñeta de vida baja ligada al latido)

**Qué:** el pulso rojo de vida baja ya no es un seno genérico: late
con el ciclo del corazón (0.9 s, B-F60 — pico justo tras cada latido,
decae hasta el siguiente) y su intensidad crece al caer la vida
(alfa 0.18–0.28 de base + hasta 0.34 de pico con vida al límite).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura (DBG temporal quitado
antes del commit): con vida=10 forzada, saturación del borde
superior 109.1 en f20 (inicio de ciclo) vs 82.3 en f60 (ciclo
avanzado) — la viñeta respira con el latido.

## 2026-12-16 — B-F85 v0.1.0 (mecha parpadeante de la granada)

**Qué:** la granada en vuelo lleva una luz roja superpuesta que
parpadea; el ritmo se acelera al agotarse la mecha (periodo 0.30 s →
0.06 s según mecha restante). Determinista sobre g_frame, así que el
oráculo y las capturas la reproducen igual.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): periodo pf 17→12 frames entre f20 y f55. Verificación por
captura: f20 (fase ON) 1163 píxeles con saturación > 190 vs f25
(fase OFF) 336 (solo crosshair de fondo) — la mecha añade ~830 px.

## 2026-12-16 — B-F86 v0.1.0 (sombras de contacto)

**Qué:** placa oscura plana (2.6× el ancho del blanco, opaca,
tono 26/23/20) bajo cada blanco o bot vivo, en y=0.02 — asienta las
figuras en el suelo, estilo blob-shadow de la época.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura: f25 sin fuego comparada
con la captura previa sin sombras — 25 píxeles nuevos de gris oscuro
neutro sobre suelo cálido en zona sin viewmodel (el arma respira con
GetTime y su borde contamina el diff directo; la zona limpia da
25/0, señal asimétrica). Nota RLSW: la placa con alfa se mezcla
errático (oscurece y aclara a la vez), por eso va opaca.

## 2026-12-16 — B-F87 v0.1.0 (contador de enemigos vivos)

**Qué:** bajo el cronómetro, "ENEMIGOS <n>" con los blancos y bots
vivos del rango (mismo tono que el marcador W/L).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): f25 vivos=6 de 6. Verificación por captura: 450 píxeles del
color exacto del texto (180,200,190) en y≈43 centro, 0 en la captura
previa sin el contador. Nota: la captura FPS_SHOT=n corta en el
frame n sin ejecutar su update — los hooks DBG deben ir en frames
previos al de la captura.

## 2026-12-16 — B-F88 v0.1.0 (pose de carrera del arma)

**Qué:** al esprintar (en suelo, sin ADS) el arma baja 0.10 y se
recoge 0.08 con transición suavizada (factor 8/s, mismo patrón que
el kick de FOV de B-F9) — pose de carrera clásica.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): f20 sprint_in=1 player_sprinting=1 grounded=1. Verificación
por captura (par caminar vs esprintar, ambas con movimiento): 5252
píxeles cambian en la zona del viewmodel.

## 2026-12-16 — B-F89 v0.1.0 (kill feed con el arma)

**Qué:** las líneas de derribo del feed nombran el arma usada:
"BLANCO 1 DERRIBADO (RIFLE)", "BOT-1 ELIMINADO (SMG)". El buffer del
feed sube de 28 a 40 caracteres, lo que además elimina el aviso
-Wformat-truncation que daba la compilación manual a -O1.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): f50 feed0='BLANCO 1 DERRIBADO (RIFLE)' tras el derribo del
blanco 0 en f46 con el rifle.

## 2026-12-16 — B-F90 v0.1.0 (precisión al cerrar la ronda)

**Qué:** la demo cuenta disparos e impactos (sin cuchillo) y al
cerrar la ronda el banner muestra "PRECISION <n>%" bajo el estado.
Los contadores viven en la capa demo y se reinician en ronda_reset()
y fps_load() — el núcleo no se toca.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): f60 disparos=5 impactos=3. Verificación por captura: con
FPS_RONDA (ronda cerrada en f2) el banner añade 958 píxeles claros
en su zona vs 14 con la ronda abierta.

## 2026-12-16 — B-F91 v0.1.0 (apuntar cancela el sprint)

**Qué:** con la mira puesta el sprint se anula en la capa demo
(input.sprint = false si input.ads) — no se corre apuntando, en
línea con la pose de carrera de B-F88 y el freno de ADS de B-F43.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): con sprint y ADS forzados, f20 player_sprinting=0; sin ADS,
player_sprinting=1.

## 2026-12-16 — B-F92 v0.1.0 (salpicadura de sangre en pantalla)

**Qué:** al recibir daño, 6 gotas rojas oscuras (posiciones fijas,
retraso escalonado de 80 ms) resbalan 55 px/s y se desvanecen en
1.2 s, junto a la viñeta de daño de B-F28.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura (golpe forzado por DBG
temporal, quitado antes del commit): f16 con golpe vs f16 control
sin golpe — 4973 píxeles cambian, 2521 oscurecidos (gotas + viñeta).

## 2026-12-16 — B-F93 v0.1.0 (estela de smoke de la granada)

**Qué:** la granada en vuelo deja una estela: cada 8 frames suelta
una nube de smoke (mismo efecto B-F40, TTL 1.4 s) en su posición —
trayectoria visible de principio a fin.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura: f70 con estela vs f70
del build anterior (sin estela) — 3651 píxeles cambian y la mayor
concentración (≈2100 px) forma una columna vertical en x≈700-800,
la trayectoria de vuelo; el resto es el borde del arma (respira con
GetTime, ruido conocido).

## 2026-12-16 — B-F94 v0.1.0 (animación de sacar el arma)

**Qué:** al cambiar de arma, el viewmodel sube desde abajo durante
el cooldown de cambio (0.35 s del motor): offset vertical de hasta
0.14 proporcional al cooldown restante.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por DBG temporal (quitado antes del
commit): offset 0.127 en f7 → 0.080 en f14 → 0.000 en f30 tras el
cambio de f5.

## 2026-12-16 — B-F95 v0.1.0 (indicador de dirección en el radar)

**Qué:** línea corta (16 px) del color del blip del jugador que sale
del centro del radar hacia el rumbo actual — gira con el yaw como
los blips.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura: 61 píxeles cambian en
la zona del radar (0-200 × 0-200) frente a la captura previa sin
cono, sin otros cambios en esa zona.

## 2026-12-16 — B-F96 v0.1.0 (racha de bajas)

**Qué:** dos o más bajas en menos de 1 s muestran un aviso dorado
centrado durante 1.5 s: "DOBLE BAJA", "TRIPLE BAJA" o "RACHA x4+".
La racha vive en la capa demo (ult_baja_t/ronda_t).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura (racha forzada por DBG
temporal, quitado antes del commit): 1194 píxeles dorados del aviso
(240,200,80) en y≈125 con racha=2 activa.

## 2026-12-16 — B-F97 v0.1.0 (silencio con M)

**Qué:** M alterna el audio completo (snd_play pasa a no-op con el
flag) y el HUD muestra "SILENCIO (M)" arriba a la izquierda mientras
dura.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación (andamiaje temporal quitado antes
del commit): con el flag forzado, DBG f20 mute=1 y 438 píxeles de
gris claro (0xbbbfc2) aparecen en la esquina superior izquierda solo
en la captura silenciada (f310, ayuda de controles ya expirada).
Nota: el HUD 2D dibuja en Y directa de imagen (sin flip), a diferencia
del resto de quads 2D.

## 2026-12-16 — B-F98 v0.1.0 (ayuda de controles al día)

**Qué:** la ayuda de los primeros 5 s ahora lista M (silencio) y una
tercera línea con ALT sigiloso, CTRL/C agacharse, SHIFT correr y
1-6 armas — cubre todos los controles actuales.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura: la tercera línea pasa
de 0 a 1095 píxeles claros; la segunda crece 984 → 1033 (texto con
"M silencio" añadido).

## 2026-12-16 — B-F99 v0.1.0 (README al día)

**Qué:** README actualizado a B-F98: resumen de las unidades B-F23…B-F98
en una sección compacta, controles completos (SHIFT, ALT, CTRL/C, TAB, P,
M, ESPACIO reinicio de ronda, auto-cambio B-F79, ADS cancela sprint) y
envs de captura al día (FPS_SHOT corta en el frame sin correr su update,
FPS_ARMA=e|l|s|c, FPS_WIN).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. (Cambios solo en documentación; sin tocar código.)

## 2026-12-16 — B-F100 v0.1.0 (trazadoras de bala)

**Qué:** cada disparo (no melee) crea una trazadora: punteado de 8 cubos
amarillo pálido (255,240,170) opaco desde el cañón hasta el punto de
impacto, ttl 0.22 s. Opaco porque el alfa en RLSW se mezcla errático
(lección B-F86). Cubos y no cilindro fino porque un cilindro de radio
0.008-0.02 no se rasteriza a distancia (triángulos degenerados).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura (andamiaje DBG temporal,
quitado antes del commit): trazadora forzada con punto de impacto real
(origen desplazado 2 m para que la línea no sea paralela a la vista) →
13.790 px en f40 y 14.024 en f48, 0 px en la baseline f25. Los
disparos reales van casi paralelos a la cámara y su línea se proyecta
en un punto: correcto geométricamente. Nota: los colores 3D llegan al
PNG con R/B intercambiados (la trazadora dibujada aparece como
(60,200,230) en el PNG).

## 2026-12-16 — B-F101 v0.1.0 (ayuda: Q/E y armas 1-7)

**Qué:** la cuarta línea de la ayuda ya no repite ALT/CTRL/SHIFT (están
en la primera) y ahora lista lo que faltaba: Q/E bordear y el arma 7
(LMG) — decía "1-6 armas" cuando son 7 teclas de arma.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura: píxeles claros de la línea
4 en f30: 2114 (texto viejo) → 2030 (texto nuevo, más corto).

## 2026-12-16 — B-F102 v0.1.0 (trazadora del disparo del bot)

**Qué:** cuando un bot dispara, una trazadora (punteado de 8 cubos, ttl
0.22 s) va de su posición al ojo del jugador: telegrafía de dónde tiran
estilo CS, además del ping de radar B-F74.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura A/B (cambio en stash y
rebuild): tras la alerta por explosión, f300 con trazadora de bot =
638 px de color trazadora, sin = 0. Antes de la alerta (f40-f250) 0 px
en ambas: los bots no disparan aún. Nota: la trazadora del jugador sí
se ve como estela radial desde el viewmodel (13.7k px en f40) — no es
un punto proyectado como se anotó en B-F100.

## 2026-12-16 — B-F103 v0.1.0 (chispas de impacto en pared)

**Qué:** cada bala que golpea pared (no blanco) suelta 3 chispas
naranjas (255,180,60) opacas que rebotan hacia el tirador (reflexión
del impacto perpendicular) con gravedad y rebote en el suelo, sin
clink (el sonido es solo del casquillo, B-F68). Vel determinista
derivada de g_frame. ttl 2 s, tamaño 0.12-0.32 m decreciente.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura A/B (stash y rebuild):
píxeles de chispa (mapeados a cian en el PNG) f100 = 9, f140 = 70,
f180 = 65, con 0 en la baseline sin chispas. Aprendizaje de RLSW: cullea
quads pequeños a distancia (una chispa de 0.3 m a 19.5 m no se
rasteriza) — por eso las chispas vuelan hacia el jugador y solo se ven
al acercarse; un cubo forzado a 5 m sí se rasteriza (52k px en el
andamiaje DBG, quitado antes del commit). Los impactos del escenario
determinista caen siempre en el muro del fondo a 19.5 m.

## 2026-12-16 — B-F104 v0.1.0 (polvo de impacto en pared)

**Qué:** cada bala que golpea pared levanta una nube de polvo beige
(188,178,158) opaca sobre el punto de impacto: crece de 0.25 a 0.95 m
en 0.7 s y desaparece. Junto a las chispas B-F103 completa el feedback
del impacto en superficie.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura: andamiaje DBG temporal
(quitado antes del commit) que acerca la nube a 4 m de la cámara →
2.009 px del polvo en la banda y=300-400 de la captura; a 19.5 m el
cull de RLSW para quads pequeños lo oculta (mismo límite que B-F103).
El A/B directo a 19.5 m queda confundido: crear el efecto desplaza los
slots del ring buffer de efectos y cambia el orden de dibujado del
resto (difusión de borde cielo/muro en la comparación).

## 2026-12-16 — B-F105 v0.1.0 (onda expansiva de la granada)

**Qué:** la explosión emite una onda expansiva visual: wireframe
naranja (255,120,60) que crece de 0.4 a 3.6 m en 0.35 s sobre el punto
del boom, junto al destello (B-F37), la quemadura (B-F80) y el smoke
(B-F40).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura A/B (stash y rebuild):
píxeles de la onda f120 = 34, f126 = 112, con 0 en la baseline sin
onda (la onda crece: más px conforme se expande).

## 2026-12-16 — B-F106 v0.1.0 (feed: bajas por granada)

**Qué:** el kill feed ya no atribuye al arma en mano las bajas del paso
de la explosión: si hubo explosión en este paso (granaderas.exploto,
que dura un solo paso), la baja se etiqueta "(GRANADA)".

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación: andamiaje DBG temporal (quitado antes
del commit) que fuerza una baja en el paso de la explosión → el feed
registra "(GRANADA)"; las bajas por bala siguen etiquetadas con el arma
("(RIFLE)", "(PISTOLA)"). En el escenario determinista la granada no
alcanza a ningún blanco, por eso se necesita el andamio.

## 2026-12-16 — B-F107 v0.1.0 (README: feedback de combate)

**Qué:** el README suma la sección B-F100…B-F106 (trazadoras, chispas,
polvo, onda expansiva y feed de granada).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. (Cambios solo en documentación.)

## 2026-12-16 — B-F108 v0.1.0 (blancos muertos se hunden)

**Qué:** al morir, un blanco se hunde en el suelo (hasta 0.45 m en 0.5 s)
en vez de quedarse flotando: lectura instantánea de qué está muerto,
estilo cuerpo que cae de CS. Solo render (offset); el respawn (B-F54)
reinicia el cronómetro de baja.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura A/B (stash y rebuild):
f64 concentra 771 px de diferencia en la fila de blancos
(x=720-960, y=160) — los bloques grises hundidos — frente al ruido
run-to-run diseminado (483 px, propio del arma que respira con
GetTime, B-F76).

## 2026-12-16 — B-F109 v0.1.0 (cierre de fase 1: verificación integral)

**Qué:** barrido de regresión de las unidades nuevas sobre el binario
final: smoke en vivo sin FPS_SHOT (25 s, sin crash) y capturas f40 /
f126 / f300 comparadas con las verificaciones originales.

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Resultados: trazadora f40 = 13.734 px (original
13.737-13.746), onda f126 = 112 (original 112), trazadora de bot
f300 = 638 (original 638): sin deriva. Nota: una pasada del smoke
salió rc=0 inmediato (evento de cierre espurio de Xvfb); repetida
inmediatamente, corrió los 25 s normal (rc=124 por timeout). No
reproducible, sin cambios de código.

## 2026-12-16 — B-F110 v0.1.0 (destello de reaparición)

**Qué:** un blanco de la galería que reaparece (B-F54) destella en
blanco 0.4 s: se distingue al instante de los muertos (grises
hundidos, B-F108) y de los vivos (rojos).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura A/B (stash y rebuild):
f274 concentra ~1.870 px y f278 ~3.410 px en las posiciones de los
blancos reaparecidos (x=700-1000) frente a la baseline sin destello.

## 2026-12-16 — B-F111 v0.1.0 (sombra de la granada en vuelo)

**Qué:** la granada activa proyecta sombra de contacto en el suelo
(cubo plano 0.5 m, color 26,23,20 como las sombras B-F86) debajo de su
posición mientras vuela (y entre 0 y 6 m).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura A/B misma-frame (stash y
rebuild): f14 = 3.207 px oscuros y f18 = 2.844 px del color de la
sombra solo con el cambio (a f10 la granada está lejos y el cull de
RLSW la oculta, 114 px de ruido).

## 2026-12-16 — B-F112 v0.1.0 (casquillo tintado por arma)

**Qué:** el casquillo eyectado lleva el latón de su arma: dorado
(genérico), plateado la pistola, cobre la escopeta. El efecto guarda el
arma del disparo (campo cw).

**Oráculo:** 84 checks VERDE + golden intacto + 0 warnings +
ASan/UBSan limpio. Verificación por captura A/B (FPS_ARMA=e, stash y
rebuild): píxeles de cobre en f36 = 3.345 con el cambio, 18 en la
baseline (ruido).

## 2026-12-22 — Modo procedural 3D (garena + raylib)

**Qué:** nuevo `build/fps_procedural_demo` con arena, maniquíes, armas y
animaciones generadas por `garena`; mallas nativas raylib y fallback de
primitivas. Se integran `gvfx`, `gprofile` y `rla_synth`; el demo clásico se
conserva. El loader IQM usa la API plural de raylib 6.2.

**Verificación:** `make test` y `make procedural-test` verdes; `make asan`
limpio; `make procedural-shot` genera primera persona y orbital, doble
captura idéntica y oráculo de píxeles. RLSW invierte R/B (quirk conocido).

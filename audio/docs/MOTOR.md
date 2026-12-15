# MOTOR — Audio (módulo 16): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 2. Premisa del backlog: **raylib trae audio maduro
> (miniaudio)** — aquí solo la capa fina de adaptación y parametrización
> (mezcla, volúmenes, buses). Este módulo vive igual que Telemetría:
> NÚCLEO puro (estado + matemática de mezcla, sin raylib, sin driver) +
> CAPA FINA raylib que aplica lo decidido al backend. El núcleo es
> "qué suena y a qué volumen/pan"; el backend es "cómo se genera el sonido".

## 1. Qué ES el audio aquí (modelo central)

- **Bus**: canal de mezcla lógico con volumen y silencio propios (música,
  sfx, ambiente, voz). Toda voz nace en un bus.
- **Voz**: una reproducción activa con ganancia, prioridad, loop y posición
  (2D: pan; 3D: posición 3D respecto al oyente). Presupuesto fijo de voces;
  al llenarse, **robo por prioridad** (época).
- **Oyente (listener)**: posición común 2D/3D; la espacialización es
  matemática pura: ganancia por caída con la distancia y pan por
  desplazamiento lateral — la MISMA fórmula para 2D y 3D (núcleo único,
  dos salidas).
- **Ducking**: cuando un bus habla, otro baja (el clásico "la música baja
  cuando hay voz"): amount + ataque + liberación, parametrizado.
- **Rotación de música**: lista ordenada que avanza al terminar (el
  backend avisa; el núcleo decide), determinista.
- Por frame: `RLA_Tick(dt)` recalcula la ganancia/pan efectivos de cada voz
  (bus × duck × espacial × voz); el backend solo LOS APLICA.

Restricción declarada: **el tick del núcleo con 32 voces ≤ 0.02 ms**,
cero malloc, y TODO el comportamiento de mezcla decidible sin hardware
(testeable headless con números exactos).

## 2. Mundo moderno (motores y librerías de audio maduras)

- **FMOD/Wwise**: mezclador por **buses y VCAs** con jerarquía de volúmenes,
  ducking parametrizado (amount/attack/release por curva), efectos por bus.
  Lección: el volumen es un GRAFO multiplicativo, no un número por sonido.
- **raylib/miniaudio** (el backend objetivo): decoders por formato, streams,
  `SetSoundVolume/Pan`/`SetMusicVolume/Pan` por instancia, audio 3D de
  cámara. Lección: el backend ya resuelve device y decodificación; lo que NO
  da es presupuesto de voces, robo por prioridad, ducking ni playlists.
- **SDL_mixer/OpenAL**: modelo de canales con grupos; OpenAL aporta el
  **modelo de distancia** (lineal, exponencial, clamped) y el listener con
  orientación. Lección: la caída con la distancia es una FÓRMULA elegible,
  no un hecho físico.

## 3. Mundo de época (hardware limitado)

- **Trackers MOD/XM (Amiga/PC)**: mezclador software con canales fijos;
  cada canal tiene volumen 0..64 y paneo FIJO por posición del patrón. El
  presupuesto de voces era LA restricción (4 canales Amiga): sonaba o se
  corta — el robo de voces existía desde siempre.
- **PSG de consolas 8-bit**: volumen CUANTIZADO 0..15 por canal; el juego
  "mezclaba" eligiendo bien los niveles, no con floats. Lección: con pocos
  niveles bien elegidos ya convence (la parametrización por escalones es
  legítima, no chapuza).
- **Paneo por posición de pantalla** (arcade/consola 16-bit): pan = f(x en
  pantalla); volumen = f(distancia al héroe) con falloff lineal simple.
  La espacialización de la época era exactamente la fórmula barata que este
  núcleo implementa.
- **Prioridades de Quake**: pocas ranuras de sonido; entrar roba la del
  que menos prioridad tiene. El presupuesto fijo con robo es diseño de época
  que los motores modernos también usan (voice management).

## 4. La fusión (qué se toma de cada lado y por qué)

| Capacidad | Tomado de | Por qué |
|---|---|---|
| Grafo de volumen: voz × bus × duck × espacial | FMOD/Wwise | el volumen como producto de capas parametrizables, cada capa con dueño claro |
| Buses con volumen/mute y jerarquía plana | FMOD (plano, sin VCAs) | 4-8 buses cubren cualquier juego; la jerarquía anidada es peso sin valor aquí |
| Presupuesto fijo de voces + robo por prioridad | trackers/Quake | coste acotado SIEMPRE (época) y comportamiento predecible |
| Falloff lineal/clamped elegible | OpenAL | fórmula explícita y testeable; la época usaba exactamente lineal |
| Pan por desplazamiento lateral 2D y 3D | época (paneo de pantalla) | la MISMA matemática sirve a los dos planos: núcleo único, dos salidas |
| Ducking amount/attack/release | FMOD/Wwise | parametrizado y suave, no todo-o-nada |
| Rotación de música determinista | trackers (orden de patrones) | lista + avance declarado; nada aleatorio sin semilla |
| Backend como capa fina (raylib) | raylib/miniaudio ya maduro | no se reimplementa mezcla de samples: se aplica ganancia/pan decidida por el núcleo |

**Descartado** (y por qué): síntesis DSP propia (raylib/miniaudio ya trae
decoders; reimplementarlos es el error que frenó a Musi), efectos por bus
(reverb/EQ: fuera de v1, el backend de raylib no los expone sin shaders),
VCAs anidados (peso sin caso aquí), streaming propio (miniaudio lo hace).
**Integrado vs. construido**: el backend de audio es raylib (se integra, no
se copia ni se reimplementa); lo construido aquí es la capa de DECISIÓN
(buses, presupuesto, espacial, ducking, playlist) que ningún backend da.

## 5. Parametrización

- Volumen de master + cada bus (0..1), mute por bus.
- Presupuesto de voces configurable en Init; robo por prioridad (mayor
  gana; empate: gana el más nuevo).
- Espacial: distancia máxima, modelo de caída (lineal / lineal-clamped),
  ganancia mínima (lo que suena a lo lejos nunca es 0 absoluto salvo que se
  pida), ley de paneo.
- Ducking: bus origen → bus destino, amount, ataque y liberación por frame.
- Escalones de volumen retro opcionales: cuantizar el resultado a N niveles
  (16 = PSG de 8-bit) — estética de época como parámetro, no como dogma.

## 6. Límites honestos

- No sintetiza ni decodifica: decide, no genera. Sin datos de muestra.
- Un solo oyente; sin oclusión ni obstrucción (fase posterior si hay
  geometría de por medio vía otros módulos).
- El ducking es por bus (no por voz) y lineal entre ataque/liberación.
- Sin hebras: el tick lo llama el juego una vez por frame; el backend de
  raylib gestiona el device en su propio hilo (el núcleo no lo sabe).
- La verificación de SALIDA real (lo que sale por los altavoces) exige el
  entorno de laboratorio; lo testeable headless es la DECISIÓN (números
  exactos de ganancia/pan/robo/ducking).

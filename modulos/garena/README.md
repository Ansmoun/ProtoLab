# garena — entidades procedurales y arena

Módulo U-14 de ProtoLab. Genera formas, humanoides de repuesto, armas y un
mapa de ejemplo sin assets externos. El núcleo es C99, determinista y de
capacidad fija: no usa `malloc`, hilos, relojes ni backend gráfico. Depende
solo de la API pública de `gmath`.

## Uso mínimo

```c
GAWorld world;
GAHumanoidDef human = {0};
GAWeaponDef rifle = {0};
GAEntity person, gun;

GA_Init(&world);
human.height = 1.8f;
human.color = 0x909090FFu;       /* 0xRRGGBBAA */
person = GA_SpawnHumanoid(&world, &human);

rifle.kind = GA_WEAPON_RIFLE;
rifle.scale = 1.0f;
rifle.color = 0xA06A32FFu;
gun = GA_SpawnWeapon(&world, &rifle);
GA_AttachWeapon(&world, person, gun);
GA_PlayHumanoidAnim(&world, person, GA_HUMAN_WALK);
GA_Tick(&world, 1.0f / 60.0f);

/* Si no hay malla externa, el maniquí procedural queda disponible. */
GA_SetMesh(&world, person, 0);

GAMap map;
GA_MapArena(&map);
float ground = GA_MapHeight(&map, 0.0f, -8.0f);
(void)ground;
```

`GA_SpawnShape` crea esfera, caja o cápsula. `GA_SpawnHumanoid` crea once
partes si `mesh_id == 0`; con una malla externa guarda `mesh_id` y deja el
skinning al host. `GA_PlayClip` anima la raíz (`part = -1`) o cualquier parte
genérica con posición, rotación o escala. `GA_AttachWeapon` coloca el arma
en la posición de la mano derecha de la raíz del humanoide.

La arena mide 72×72 m e incluye dos sites, plataforma central, rampas,
escaleras de 0.25 m, cobertura, columnas y cuatro spawns. No copia geometría
ni assets de Counter-Strike 1.6; adopta principios de level design.

## Límites

32 entidades, 16 partes por entidad, 12 tracks y 8 keys por track; 256 cajas
y 32 rampas por mapa. Los IDs incluyen generación para invalidar handles
antiguos al reutilizar slots.

## Verificación

```sh
make test          # gtest, fuzz determinista, golden y presupuesto
make golden        # regenera golden/garena_state.bin
make demo          # demo headless y doble render en memoria
make shot          # PNG + doble PNG idéntico + oráculo de píxeles
make asan          # ASan/UBSan del oráculo
make asan-visual   # ASan/UBSan del demo visual y su oráculo
```

`make shot` produce `demo/captura_final.png` con el comando exacto
`./build/garena_demo --shot demo/captura_final.png` y comprueba dimensiones,
colores, geometría del mapa, maniquí y arma mediante `tests/pixel_oracle.py`.

Presupuesto medido con GCC -O2: 1000 ticks con 8 humanoides ≈ 1.5 ms
(límite de la prueba: 100 ms). Las cifras de la última ejecución están en
`tests/ultima_corrida.log` y `ESTADO.md`.

## Documentación

- `docs/DISENO.md`: contrato de API, animación, mapa y demo.
- `docs/REFERENCIAS.md`: referencias adoptadas y exclusiones deliberadas.

# MOTOR — gworld: quién posee el mundo en cada motor, y qué fusionamos

## Los dos mundos

**Era clásica (edict de Quake/GoldSrc, documentado a fondo en Xash3D).**
El mundo es UNA tabla plana de `edict_t` con campos fijos, allocated en
bloque al arrancar, con `free`/`entnum`/`serialnumber`: el handle es
(entnum, serial) y una lápida incrementa el serial al liberar — el
handle viejo nunca resucita. Cada entidad lleva su función `think` con
`nextthink`: el ciclo de vida lo posee la entidad, no el sistema. Sin
malloc por frame, determinista por índice. Los juegos de Build (mapas
declarados en datos) van por el mismo camino.

**Modernos (Godot SceneTree, Unity GameObject/Component, DOTS).**
Jerarquía de nodos con señales (Godot), GameObject + componentes
añadidos en runtime (Unity), o ECS puro con archetypes y queries por
tipo (DOTS/Bevy): composición flexible y queries ricas, a cambio de
alocación dinámica y orden de iteración que hay que domesticar.

## Qué fusionamos (y qué dejamos fuera)

1. **Tabla plana con ids generacionales** (edict): spawn devuelve
   handle (gen<<16|index); destroy lápida (gen+1); el handle viejo
   devuelve GW_ALIVE_NO. La iteración va por índice — orden de
   actualización determinista sin schedule.
2. **Componentes en tablas planas POR TIPO** (composición moderna hecha
   datos): cada tipo de componente registra tamaño y techo; sus slots se
   asignan por índice de entidad. Attach/Get/Detach O(1). Sin
   archetypes (v1): un slot por entidad y tipo basta para la casa.
3. **Queries por tipo** (moderno, versión mínima): iterar las entidades
   que TIENEN un componente, por orden de índice — determinista. Área
   (queries espaciales) fuera de v1: gstream/gtiles ya cullan por
   región; el mundo no duplica.
4. **Ciclo de vida por fases con orden fijo** (era clásica): el
   consumidor llama en orden (input → think → física → render); el
   mundo solo garantiza QUE la iteración es determinista y QUE los
   muertos de esta frame no vuelven a pensar (lápida inmediata, filtro
   en la iteración).
5. **Serialización de escena: v0.2** (anotado, no en esta unidad).
6. **Fuera de alcance consciente**: jerarquía de padres (ganchos ya la
   posee: compose ahí, no aquí — el mundo no duplica), señales/eventos
   (gevent es el bus), física (gphys 8).

## Hallazgos de implementación

1. **Reuso de ranuras es parte del contrato edict**: un spawn secuencial
   que nunca reusa ranuras muertas llena el mundo de lápidas inútiles y
   contradice a Quake. Lista libre LIFO: determinista y O(1).
2. **La lápida limpia componentes AHORA** (no al reusar): si no, un
   respawn hereda los componentes del muerto — el oráculo lo exige con
   "componentes limpiados en la lápida".
3. **Las demos gemelas heredan setup sin Shutdown**: dos módulos seguidos
   (gjob, gworld) cayeron en lo mismo — GJ_Init/GW_Init devuelven -1 si
   ya hay un mundo vivo y el que ignora el retorno compara mundos
   distintos creyendo que son gemelos. Regla de la casa: Shutdown antes
   de cada gemelo Y check del retorno de Init.
4. **Serializar TODO el mundo es el formato más simple que funciona**:
   volcar celdas y slots completos (no solo vivos) preserva lápidas y
   generaciones — un handle guardado en un savegame sigue siendo válido
   tras cargar. El reuso de la lista libre se reconstruye con el mismo
   LIFO del arranque.
5. **El techo de slots es tamaño de escena**: un tipo con maxSlots por
   defecto (4096) serializa 49 KB aunque tenga 3 entidades; declarado
   a 64, la misma escena son 868 bytes.
6. **Tick completo de 4096 entidades = 0.0174 ms**: la iteración es un
   barrido de índices con un filtro de 2 bytes por entidad; la query
   por tipo no construye nada. Sin archetypes el margen sobra para la
   casa.

## Coste declarado

Spawn/destroy/attach/get O(1); iteración O(entidades). Cero malloc tras
Init. Contrato: tick completo (iterar + filtrar muertos) de 4096
entidades ≤ 0.05 ms.

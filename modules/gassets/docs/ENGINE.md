# MOTOR — gassets: cómo gestionan los recursos los motores, y qué fusionamos

## Los dos mundos

**Era clásica (WAD/PK3/GRP, Xash3D filesystem, Build).** El asset se
busca por NOMBRE en una cadena de raíces con orden fijo
(rodir → basedir → gamedir, ficha X20); el "id" es el nombre mismo
(internado con hash) y las dependencias son implícitas (el WAD carga
las textures que su mapa pide). Recarga = remontar el paquete. Sin
metadatos: rápido y frágil.

**Moderno (Godot UIDs, Unity Addressables, Unreal AssetRegistry).** El
asset tiene ID ESTABLE (UID) independiente de la ruta, un manifiesto
EXPLÍCITO de dependencias (Godot: .import + deps; Unreal: registry), y
el hot-reload es un estado del pipeline: cambiar un asset marca
SUCIOS a sus dependientes transitivos (ficha G2: recarga en caliente
de Godot reconstruye por dependencias).

## Qué fusionamos (y qué dejamos fuera)

1. **Id estable internado por nombre** (ambos mundos, ficha G2 y X20):
   FNV-1a del nombre → id corto; el nombre vive en una tabla plana;
   nunca caduca durante la sesión.
2. **Versiones por publish** (moderno): cada publicación de un asset
   sube su versión; el consumidor puede comparar la versión que retuvo
   con la vigente — la base del hot-reload sin hilos ni relojes.
3. **Manifiesto de dependencias EXPLÍCITO con propagación sucia
   transitiva** (moderno): registerDep(textura, atlas); cuando atlas
   se republica, textura queda SUCIA aunque su bytes no hayan
   cambiado — el consumidor decide reconstruir. Propagación en orden
   de índice: determinista.
4. **Máquina de recarga determinista** (época, hecha estado): los
   sucios se consumen en orden de id (no en orden de suciedad); un
   contador de recargas por asset; el HOST detecta el cambio (mtime,
   montaje GPK, red) y llama publish — el módulo es el estado puro.
5. **Fuera de alcance (v1)**: I/O de ficheros y contenedor GPK (v0.2,
   montará gpack), caché de import, compresión, streaming (gstream 6).

## Hallazgos de implementación

1. **El size que no se mide, desborda**: el oráculo ASAN cazó un
   global-buffer-overflow REAL en un test que pasaba un literal más
   corto que el size declarado (y el mismo error estaba en la demo).
   El contrato publish(bytes, size) confía en el llamador: medir con
   sizeof/strlen, nunca estimar.
2. **stats es un contrato más**: el contador de assets registrados no
   se actualizaba en GA_Id — un check trivial lo exigió. Si está en la
   struct de stats, se actualiza en la operación.
3. **El callback de recarga reporta la versión PROPIA**: el dependiente
   sucio por propagación no cambia de versión (sus bytes son los
   mismos); reportar la versión de la causa sería mentirle al
   consumidor.
4. **Propagación por punto fijo en orden de aristas**: sin topológica ni
   cola — repetir el barrido de aristas hasta que no haya cambios es
   O(aristas × profundidad) y determinista; con 4096 aristas y 1000
   assets en cadena el ciclo completo mide 0.004 ms.

5. **El parche es un orden, no un flag**: la resolución por fuentes
   "último montado gana" reproduce la jerarquía rodir→basedir→gamedir
   de Xash3D con una lista LIFO — quitar el mod devuelve la base sin
   copiar nada.
6. **Tercera mordida del mismo patrón**: re-iniciar sin Shutdown hereda
   estado (gjob, gworld, y ahora el puente gassets con su lista de
   fuentes estática). Regla definitiva de la casa: TODO módulo con
   estado global necesita Reset/Shutdown explícito y las demos gemelas
   lo llaman SIEMPRE.

## Coste declarado

Resolve/publish/depend O(1) amortizado (tablas planas); propagación
sucia O(aristas del subgrafo afectado); cero malloc tras Init.
Contrato: ciclo publish+propagar+consumir de 1000 assets ≤ 0.05 ms.

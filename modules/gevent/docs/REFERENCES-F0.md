# REFERENCIAS — gevent F0 (filtrado por tag + tráfico del bus)

## Fuentes que sostienen la unidad

- **Unity/Godot signals** (ficha de signals, docs/ENGINE.md §2) — la
  suscripción conoce el canal y el remitente; el filtrado por origen
  (tag) es parte de la SUSCRIPCIÓN, no un if del consumidor. Sostiene:
  `GEV_OnTag` con máscara — el suscriptor declara qué tags acepta.
- **Event buses pub/sub** (docs/ENGINE.md §2) — el bus del operador
  reporta tráfico por canal; sin métricas por canal no se puede
  presupuestar el frame. Sostiene: estadísticas por evento
  (emitted/dispatched/skipped/drops) en tabla fija.
- **Traces de la era (SNES/DOOM)** — el flujo de mensajes por sistema
  se contaba en el punto fijo del frame; la contabilidad vive en el
  bus, no en los clientes. Sostiene: contar en emit_common y en el
  pase de despacho, nunca dentro de los callbacks.

## Prácticas del oficio

- "Si no está contado, no está presupuestado" (B4 bgfx): el tráfico
  del bus es presupuesto del frame; las estadísticas por evento son
  la respuesta a "¿quién llena la cola?".

## Descartes documentados (esta unidad)

- **Wildcard/patrones en el nombre del evento**: matching de strings
  por alloc y sin presupuesto fijo; el nombre exacto + tag filtra lo
  que un patrón haría. Descartado.
- **Contadores por suscriptor (tráfico individual)**: explota la
  memoria (subs × contadores) y no responde "¿quién llena la cola?"
  mejor que el agregado por evento. Descartado.
- **Tabla de tráfico dinámica/malloc**: tabla fija de 16 nombres en
  orden de primera aparición; llena = los eventos nuevos no se
  rastrean (documentado, el global sigue contando todo).

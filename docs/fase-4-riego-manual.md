# Fase 4: base local de riego manual

## API del driver preparada

`startManualPump(durationMinutes)` acepta una duración entera de 1 a 30 minutos. Devuelve `true` solo cuando el temporizador quedó programado y la salida se activó. Devuelve `false` si el riego manual está deshabilitado, ya existe una activación, la duración es inválida o falla el temporizador. `stopPump()` cancela también una activación manual. El tiempo se convierte a microsegundos en 64 bits.

La función requiere `PUMP_MANUAL_ENABLED = true`, además de pin y polaridad válidos. Está habilitada por solicitud del usuario con GPIO23 y activación LOW. La prueba de tres segundos tiene su propio permiso y no puede solaparse con un riego manual.

## Integración implementada en código

El servidor ofrece los endpoints de inicio, consulta y parada descritos en [el contrato de riego manual](../../invernadero__server/docs/contratos-api/riego-manual.md). La migración 13 y el servidor actualizado ya están publicados. Se debe cargar el firmware compatible para usar estas órdenes.

El WebSocket recibe `irrigation.start` con UUID requestId, durationMinutes y expiresAt Unix en milisegundos, o `irrigation.stop` con el UUID original. El firmware contesta `irrigation.ack` con requestId, action (start o stop) y accepted. Se rechazan inicios vencidos, duplicados que pretendan reactivar una operación, duraciones inválidas, configuración deshabilitada o salida ocupada.

Al apagarse la salida, envía `irrigation.finished` con requestId y reason (finished o cancelled). Repite esa notificación cada dos segundos hasta recibir `irrigation.finished.ack`, que el servidor envía después de persistirla. Mientras ese fin siga pendiente no acepta otro inicio. El interés se conserva en RAM durante una desconexión; un reinicio de la placa lo pierde. En ese caso el servidor mantiene la incertidumbre y se puede solicitar parada para confirmar que la salida está apagada.

La prueba existente de tres segundos conserva pump.test y pump.stop. La salida manual y la de prueba comparten el bloqueo físico y no se solapan. El automático de la fase 6 comparte este motor confirmado; no hay protección por caudal o nivel.

## Pendiente de activación y hardware

La migración 13 y el servidor se publicaron en producción el 29 de noviembre de 2026: Worker 9bc5fbaf-7a1d-48a7-a9fc-00186e5dd384 e instancia de contenedor versión 15. La prueba y el manual están habilitados localmente por autorización del usuario. El sketch completo compiló para ESP32 Dev Module en un contenedor temporal usando configuración de ejemplo. Falta cargarlo con la configuración privada, completar Wi-Fi, confirmar la polaridad real y ejecutar las pruebas físicas de fase 3. Las pruebas con dobles de GPIO y transporte no acreditan el funcionamiento de una bomba real.

## Verificación del 29 de noviembre de 2026

Compilación completa: ESP32 Dev Module (`esp32:esp32:esp32`), núcleo Espressif 4.0.0, DHT sensor library 1.4.7, Adafruit Unified Sensor 1.1.15, WebSockets 2.7.2 y ArduinoJson 7.4.2. La configuración de ejemplo sustituyó a la privada solo en una copia de compilación; no se incluyeron credenciales reales ni se cargó la placa. Uso: 1226748 bytes de programa (93 % de la partición predeterminada) y 53300 bytes globales (16 % de RAM). La versión 3.x del núcleo indicada en la guía original no fue recompilada en esta comprobación.

Las 149 pruebas unitarias del servidor y los cinco escenarios C++ nativos pasaron. La integración en PostgreSQL local desechable verificó solicitudes, idempotencia, exclusión, aceptación, rechazo, parada, estados inciertos y reversión de la migración sin pérdida de operaciones. La migración se verificó primero en local y luego se aplicó en producción el 29 de noviembre de 2026.

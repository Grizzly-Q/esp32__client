# ESP32: lectura y comunicación

Abrir `esp32_monitoring.ino` en Arduino IDE. Seleccionar ESP32 Dev Module e instalar el paquete ESP32 de Espressif 3.x y las bibliotecas DHT sensor library, Adafruit Unified Sensor, WebSockets de Markus Sattler y ArduinoJson 7.x.

Copiar `config.example.h` a `config.h` si no existe y completar allí el nombre y contraseña de Wi-Fi y la credencial privada del ESP32. No publicar `config.h` ni compartir credenciales. La placa necesita acceso a Internet y sincronización NTP. El certificado público está en `certificado_raiz.h`.

El firmware está configurado para el controlador 2 del Invernadero Demo 02: ID 4 para humedad ambiental, 6 para nivel de agua, 5 para suelo y 9 para temperatura. Los ID se verificaron en PostgreSQL el 28 de noviembre de 2026 y el sensor de temperatura se registró con unidad °C. Se configuran mediante constantes en config.h; no son pines físicos. El controlador 2 fue habilitado el 28 de noviembre de 2026; la conexión física sigue pendiente.

Los pines son GPIO34 para la salida AO del sensor de suelo, GPIO18 para el flotador superior, GPIO19 para el inferior y GPIO4 para los datos del DHT11. Los flotadores usan INPUT_PULLUP y se interpretan como activos con HIGH, según lo observado por el usuario. Un cable desconectado también puede dar HIGH; verificar ambos estados y el cableado antes de confiar en la lectura. GPIO4 interviene en el arranque; la salida AO no debe exceder 3,3 V. GPIO23 (D23) está reservado para la entrada de control del relé; conectar ahí la señal IN del módulo.

El porcentaje de suelo es una referencia de demostración interpolada entre 4095 al aire (0 %) y 1104 en agua (100 %); no es una calibración de humedad real de suelo. El nivel usa valores representativos, no una medición exacta: 10 % si ninguno está activo, 45 % si solo está activo el inferior y 80 % si ambos están activos. Si solo está activo el superior, se rechaza esa lectura. Confirmar la orientación de los contactos antes de enviar datos. Estos valores quedan guardados como porcentajes en el servidor.

El Monitor serie usa 115200 baudios y muestra lecturas cada dos segundos. La comunicación envía histórico aproximadamente cada 30 segundos y atiende solicitudes temporales por WebSocket. La conexión en vivo debe ser solicitada por un cliente autorizado; la conexión abierta por sí sola no produce lecturas rápidas. Las funciones de comunicación y su certificado deben probarse en la placa y contra el despliegue real; no se ha verificado aquí la conexión de extremo a extremo.

[Contrato de comunicación](../docs/protocolo.md).

La [guía de fase 1](../docs/fase-1-sensores-conexion.md) describe la configuración, los mensajes esperados y la validación de lecturas contra el historial. La confirmación HTTP muestra recibidas, insertadas y duplicadas; los identificadores se validan antes de iniciar la comunicación.

La [guía de fase 2](../docs/fase-2-monitoreo-alertas.md) explica el monitoreo solicitado por reglas internas, sin espectadores, y las pruebas de renovación, cancelación y reconexión.

## Prueba manual de bomba

La [fase 3](../docs/fase-3-bomba.md) detalla la validación física y las pruebas del driver. La [fase 4](../docs/fase-4-riego-manual.md) incorpora la función local `startManualPump` de 1 a 30 minutos; su protocolo y endpoints con historial ya están implementados en código; la migración 13 y el servidor ya se publicaron; falta cargar la placa y validar físicamente. `PUMP_MANUAL_ENABLED` y `PUMP_TEST_ENABLED` están en `true` por solicitud del usuario.

`bomba_config.h` usa GPIO23, encendido HIGH y reposo LOW según la prueba del 29 de noviembre de 2026: con el cableado actual la bomba arrancó en el reposo HIGH anterior. Falta comprobar el nuevo reposo físico y el arranque de la placa. `PUMP_TEST_ENABLED` y `PUMP_MANUAL_ENABLED` están en `true`; esta configuración no equivale a una prueba física realizada. Con la bomba desconectada, verificar que el relé permanezca apagado al arrancar y reiniciar, y probar la activación y el apagado. Nunca alimentar la bomba desde un GPIO.

El servidor actualizado admite `POST /controllers/:id/pump/test` y `POST /controllers/:id/pump/stop` con access token ADMIN del invernadero. La primera orden activa la salida tres segundos como máximo mediante un temporizador ESP-IDF independiente del bucle de red. La segunda solicita apagado inmediato. También se apaga al detectar desconexión; no hay reintentos automáticos. La placa rechaza activaciones vencidas, duplicadas, simultáneas o sin configuración válida y confirma cada orden por `pump.ack`. La confirmación indica la salida aplicada, no caudal ni funcionamiento mecánico.

Esta prueba es supervisada: no incluye interbloqueo por nivel de agua ni detección de trabajo en seco. Falta compilar y cargar esta versión en el ESP32 y verificar físicamente duración, apagado manual, pérdida de conexión y reinicio antes de conectar la bomba. El servidor actualizado se desplegó el 24/11/2026; aún falta la prueba de extremo a extremo con la placa.

Para diagnosticar, reiniciar la placa con el Monitor serie a 115200 baudios y revisar los mensajes de Wi-Fi, NTP, WebSocket y telemetría. No compartir contraseñas ni credenciales. El estado HTTP de telemetría y la conexión WebSocket son independientes; que se envíe historial no garantiza monitoreo en vivo.

El 29 de noviembre de 2026 se verificó la compilación completa con Espressif 4.0.0 y configuración de ejemplo; versiones y consumo de memoria en la [guía de fase 4](../docs/fase-4-riego-manual.md). No se ha cargado ni probado esta versión en hardware.

Las [fases 5 y 6](../docs/fase-5-6-riego-automatico.md) incorporan riego por humedad decidido por el servidor. El comando irrigation.start distingue mode Manual y Automatico. PUMP_AUTOMATIC_ENABLED está habilitado localmente; cada invernadero necesita una configuración explícita del administrador.

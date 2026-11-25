# ESP32: lectura y comunicación

Abrir `esp32_monitoring.ino` en Arduino IDE. Seleccionar ESP32 Dev Module e instalar el paquete ESP32 de Espressif 3.x y las bibliotecas DHT sensor library, Adafruit Unified Sensor, WebSockets de Markus Sattler y ArduinoJson 7.x.

Copiar `config.example.h` a `config.h` si no existe y completar allí el nombre y contraseña de Wi-Fi y la credencial privada del ESP32. No publicar `config.h` ni compartir credenciales. La placa necesita acceso a Internet y sincronización NTP. El certificado público está en `certificado_raiz.h`.

El firmware está configurado para el controlador 3: ID 7 para humedad ambiental, 8 para nivel de agua y 9 para humedad del suelo. Registrar además un sensor de tipo `Temperatura` para el controlador 3 y colocar el ID asignado en `ID_TEMPERATURA` en `config.h`; el DHT11 enviará temperatura y humedad por separado. El programa no inicia la comunicación mientras falte ese ID.

Los pines son GPIO34 para la salida AO del sensor de suelo, GPIO18 para el flotador superior, GPIO19 para el inferior y GPIO4 para los datos del DHT11. Los flotadores se interpretan como contactos entre GPIO y GND: LOW significa activo. Verificar que cada uno esté activo cuando el agua alcanza su altura. GPIO4 interviene en el arranque; la salida AO no debe exceder 3,3 V. GPIO23 (D23) está reservado para la entrada de control del relé; conectar ahí la señal IN del módulo.

El porcentaje de suelo es una referencia de demostración interpolada entre 4095 al aire (0 %) y 1104 en agua (100 %); no es una calibración de humedad real de suelo. El nivel usa valores representativos, no una medición exacta: 10 % si ninguno está activo, 45 % si solo está activo el inferior y 80 % si ambos están activos. Si solo está activo el superior, se rechaza esa lectura. Confirmar la orientación de los contactos antes de enviar datos. Estos valores quedan guardados como porcentajes en el servidor.

El Monitor serie usa 115200 baudios y muestra lecturas cada dos segundos. La comunicación envía histórico aproximadamente cada 30 segundos y atiende solicitudes temporales por WebSocket. La conexión en vivo debe ser solicitada por un cliente autorizado; la conexión abierta por sí sola no produce lecturas rápidas. Las funciones de comunicación y su certificado deben probarse en la placa y contra el despliegue real; no se ha verificado aquí la conexión de extremo a extremo.

[Contrato de comunicación](../docs/protocolo.md).

## Prueba manual de bomba

`bomba_config.h` reserva el GPIO23, pero mantiene `PUMP_TEST_ENABLED = false` y el nivel de activación en -1. Confirmar si el módulo de relé se activa con LOW o HIGH; configurar ese nivel y habilitar la prueba solo después de comprobar el cableado. Con la bomba desconectada, verificar que el relé permanezca apagado al arrancar y reiniciar, y probar la activación y el apagado. Nunca alimentar la bomba desde un GPIO.

El servidor actualizado admite `POST /controllers/:id/pump/test` y `POST /controllers/:id/pump/stop` con access token ADMIN del invernadero. La primera orden activa la salida tres segundos como máximo mediante un temporizador ESP-IDF independiente del bucle de red. La segunda solicita apagado inmediato. También se apaga al detectar desconexión; no hay reintentos automáticos. La placa rechaza activaciones vencidas, duplicadas, simultáneas o sin configuración válida y confirma cada orden por `pump.ack`. La confirmación indica la salida aplicada, no caudal ni funcionamiento mecánico.

Esta prueba es supervisada: no incluye interbloqueo por nivel de agua ni detección de trabajo en seco. Falta compilar y cargar esta versión en el ESP32 y verificar físicamente duración, apagado manual, pérdida de conexión y reinicio antes de conectar la bomba. El servidor actualizado se desplegó el 24/11/2026; aún falta la prueba de extremo a extremo con la placa.

Para diagnosticar, reiniciar la placa con el Monitor serie a 115200 baudios y revisar los mensajes de Wi-Fi, NTP, WebSocket y telemetría. No compartir contraseñas ni credenciales. El estado HTTP de telemetría y la conexión WebSocket son independientes; que se envíe historial no garantiza monitoreo en vivo.

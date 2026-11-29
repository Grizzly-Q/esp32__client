# Cliente ESP32 del invernadero

Firmware Arduino independiente del servidor NestJS. Lee DHT11, humedad del suelo y dos flotadores; envía mediciones por HTTPS y atiende monitoreo y riego por WebSocket seguro.

## Organización

- `esp32_monitoring.ino`: arranque y bucle principal.
- `sensores.cpp`: DHT11 en GPIO4, suelo en GPIO34 y flotadores en GPIO18/19.
- `comunicacion.cpp`: Wi-Fi, NTP, TLS, telemetría y órdenes confirmadas.
- `bomba.cpp` y `bomba_config.h`: relé GPIO23, apagado por temporizador y exclusión entre prueba, manual y automático.
- `config.h`: configuración privada excluida de Git; `config.example.h` es la plantilla sin secretos.

## Configuración y carga

Abrir `esp32_monitoring/esp32_monitoring.ino` en Arduino IDE y seleccionar la placa y puerto correspondientes. La compilación se verificó para ESP32 Dev Module con núcleo Espressif 4.0.0, DHT sensor library 1.4.7, Adafruit Unified Sensor 1.1.15, WebSockets 2.7.2 y ArduinoJson 7.4.2.

Completar Wi-Fi en `config.h` y conservar la credencial propia del equipo. La configuración actual corresponde al controlador 2 del Invernadero Demo 02: humedad ambiental 4, suelo 5, nivel 6 y temperatura 9. Los ID son registros de la API, no pines. El controlador está habilitado administrativamente.

GPIO23 usa encendido HIGH y reposo LOW según la prueba de la conexión actual. Las funciones de bomba están habilitadas en el código. La lógica solicita reposo al iniciar; el estado eléctrico durante el arranque todavía requiere comprobación. El modo automático requiere además una configuración activa del invernadero y una lectura nueva por debajo del umbral.

Compilar y cargar con la configuración privada; el Monitor serie usa 115200 baudios. No publicar config.h ni sustituir la validación TLS por setInsecure. El firmware usa una red Wi-Fi existente y no crea un punto de acceso.

## Funcionalidades y documentación

- [Fase 1: sensores y conexión](docs/fase-1-sensores-conexion.md).
- [Fase 2: monitoreo para alertas](docs/fase-2-monitoreo-alertas.md).
- [Fase 3: prueba de bomba](docs/fase-3-bomba.md).
- [Fase 4: riego manual confirmado](docs/fase-4-riego-manual.md).
- [Fases 5 y 6: configuración y riego automático](docs/fase-5-6-riego-automatico.md).
- [Protocolo base de comunicación](docs/protocolo.md).
- [Detalle del sketch](esp32_monitoring/README.md).

Suelo y nivel todavía utilizan referencias de demostración. Se verificaron compilación completa y pruebas simuladas; las comprobaciones físicas y de conectividad de esta versión se realizarán posteriormente. No hay interbloqueo por caudal o nivel de agua.

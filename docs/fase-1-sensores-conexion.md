# Fase 1: sensores y conexión

## Estado

El firmware incluye lectura local, HTTPS periódico y WebSocket con certificado CA. La comunicación no arranca si algún ID está pendiente, es inválido o está repetido. El diagnóstico identifica la posición del sensor problemático sin imprimir credenciales. Se verificó la cuenta indicada por el usuario: invernadero 2, controlador 2, ID 4 (humedad ambiental), 6 (nivel), 5 (suelo) y 9 (temperatura, registrado en esta fase). La plantilla y la configuración privada usan esos ID; el driver utiliza las mismas constantes. El controlador 2 está habilitado administrativamente, pero sigue desconectado.

Una respuesta HTTP 200 válida muestra las cantidades recibidas, insertadas y duplicadas. Sin confirmación válida o ante un fallo temporal se conserva el JSON para reintentar sin cambiar los identificadores de lectura. No existe almacenamiento persistente de lotes pendientes: reiniciar la placa los pierde.

## Comprobación con la placa

1. En la aplicación, consultar `GET /greenhouses/{id}/sensors` con JWT de un miembro y comprobar los ID, tipos y unidades. La temperatura debe tener su propio registro `Temperatura`, separado de `HumedadAmbiental`.
2. Completar `config.h` con Wi-Fi, credencial vigente del equipo, ID de temperatura y los demás ID verificados. Mantenerlo fuera de Git. El controlador debe estar activado en el servidor.
3. Compilar `esp32_monitoring.ino` con ESP32 Dev Module, Espressif 3.x, DHT sensor library, Adafruit Unified Sensor, WebSockets de Markus Sattler y ArduinoJson 7.x.
4. Cargarlo en el puerto COM de la placa y abrir el Monitor serie a 115200. Confirmar conexión Wi-Fi, NTP y el mensaje de WebSocket autenticado.
5. Esperar al menos 30 segundos y comprobar `Telemetria aceptada` con cantidades coherentes. Consultar el historial de cada sensor mediante `GET /telemetry/sensors/{sensorId}/history?period=day` con JWT humano y comprobar valores, unidades y fechas recientes.
6. Desconectar y restablecer Wi-Fi: verificar reconexión, reintento del mismo lote y ausencia de duplicados. No enviar lecturas ficticias a producción para probarlo.

Suelo y nivel usan referencias de demostración. Se restituyó LOW como estado activo para ambos flotadores según la última observación del usuario; falta verificar cada posición en la placa y calibrar el suelo; los porcentajes de nivel no son una medición continua. Una respuesta de la API confirma recepción, no precisión física del sensor.

## Verificación pendiente

Se emitió una credencial para el controlador 2 y se guardó en `config.h`, excluido de Git. No se revocaron claves anteriores. El dominio y los cuatro ID están configurados; Wi-Fi continúa pendiente. El certificado CA pudo analizarse y está dentro de su vigencia, lo que no sustituye comprobar TLS en la placa. El controlador 2 fue habilitado por solicitud del usuario y se comprobó que la credencial privada del firmware autentica correctamente. Sigue desconectado hasta conectar la placa y completar Wi-Fi.

En la revisión del 28 de noviembre de 2026 no se detectaron puertos serie ni Arduino CLI/PlatformIO disponibles. No se compiló, cargó ni comprobó el firmware con hardware. La fase termina al completar las pruebas anteriores con la placa y verificar las mediciones en el historial real.

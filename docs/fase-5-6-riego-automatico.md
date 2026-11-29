# Fases 5 y 6: configuración y riego automático

El servidor guarda un bloque por invernadero con porcentaje mínimo, duración en minutos y activación. El [contrato de API](../../invernadero__server/docs/contratos-api/riego-automatico.md) describe los endpoints. No se envía una configuración al ESP32 para que decida por su cuenta: el servidor toma la decisión a partir de las lecturas validadas y solicita un ciclo concreto.

El motor se suscribe al suelo sin espectadores. Si una muestra nueva y fresca está por debajo del mínimo, no hay riego abierto y el disparador está armado, registra una ejecución Automatico y envía irrigation.start con mode Automatico, requestId, durationMinutes y expiresAt. La placa usa startAutomaticPump, con límite de 30 minutos y exclusión compartida con pruebas y manual. PUMP_AUTOMATIC_ENABLED controla la autorización local.

La aceptación, parada y finalización usan los mismos mensajes confirmados de fase 4. El historial conserva configuración y duración prevista, con usuario nulo. Un resultado incierto bloquea nuevos ciclos hasta reconciliar la salida.

Tras un ciclo no se riega otra vez solo porque el suelo siga bajo. Se requieren al menos 60 segundos desde su fin y una muestra recuperada hasta el mínimo para rearmar, antes de un descenso nuevo. El servidor persiste ese estado; no reproduce lecturas viejas después de reiniciar ni reenvía encendidos.

La configuración usa GPIO23 y activación HIGH: con el reposo HIGH anterior, la bomba arrancó al conectar su fuente. El nuevo reposo LOW aún requiere prueba física. La lógica, las pruebas nativas y la compilación no sustituyen las comprobaciones con Wi-Fi y hardware acordadas para más adelante. El automático no incorpora un interbloqueo por nivel de agua o caudal.

## Compilación repetible sin secretos

El Dockerfile test/compilacion/Dockerfile prepara herramientas locales reutilizables: núcleo ESP32 4.0.0 y las versiones de bibliotecas usadas en fase 4. La compilación usa una copia del sketch bajo build/esp32-check con config.example.h en lugar del config.h privado. No cargar esa copia de ejemplo en la placa: no contiene Wi-Fi ni credenciales reales.

## Estado verificado

Migración 14 y servidor publicados el 29 de noviembre de 2026, Worker 6ccd42aa-4a49-42bb-b292-cca6494c4864, contenedor versión 16. No se guardó un umbral ni se activó una configuración de producción. Pasaron 150 pruebas del servidor y la integración local de ambos modos. Las comprobaciones de conectividad y hardware quedan en la fase 7.

La compilación completa del firmware con los permisos locales habilitados pasó con Espressif 4.0.0: 1228044 bytes de programa (93 %) y 53324 bytes globales (16 % de RAM). Se verificaron seis escenarios nativos que incluyen automático independiente, exclusión y ambas polaridades. Para repetirlos en PowerShell: `./test/bomba/run.ps1`.

Con la copia de ejemplo preparada, se puede repetir la compilación con `docker build --target verificar --output type=cacheonly --file test/compilacion/Dockerfile build/esp32-check`. El destino herramientas permite conservar una imagen de compilador si se necesita. Ninguna de estas pruebas carga la placa ni utiliza sus credenciales reales.

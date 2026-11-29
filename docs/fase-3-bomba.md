# Fase 3: prueba del relé y apagado

## Preparado en código

`testPump()` activa una prueba de tres segundos cuando la configuración lo permite. `stopPump()` apaga inmediatamente. Un temporizador ESP-IDF independiente del bucle de red apaga la salida al terminar. Se rechazan activaciones simultáneas y no se activa la salida si falla la programación del temporizador. Las órdenes existentes del servidor son `POST /controllers/2/pump/test` y `POST /controllers/2/pump/stop`, con JWT ADMIN del invernadero.

`bomba_config.h` habilita la prueba y el riego manual con GPIO23, encendido HIGH y reposo LOW. El cambio responde a la prueba del 29 de noviembre: con el reposo HIGH anterior la bomba arrancó al conectar su fuente. La nueva configuración aún no se ha probado físicamente. El firmware actualizado debe cargarse antes de usarlo.

## Verificación física pendiente

1. Confirmar IN del relé en GPIO23 y si su activación es LOW o HIGH; no deducir la polaridad a partir del pin.
2. Con la bomba desconectada, definir `PUMP_ACTIVE_LEVEL` y habilitar solo `PUMP_TEST_ENABLED`. Verificar relé apagado al arrancar y reiniciar.
3. Solicitar la prueba: comprobar encendido y apagado a los tres segundos. Solicitar parada durante la prueba y verificar apagado inmediato.
4. Durante otra prueba, cortar Wi-Fi y comprobar apagado. Probar también desconexión WebSocket y reinicio.
5. Solo después de comprobar el relé sin carga, realizar una prueba supervisada con la bomba conectada y agua suficiente.

La confirmación `pump.ack` informa el estado de la salida; no demuestra caudal. No hay todavía interbloqueo por nivel de agua ni detección de relé pegado.

## Pruebas automáticas del driver

`test/bomba/preparar.py` copia el driver real a `build/bomba-tests` y añade dobles de Arduino/ESP-IDF. Nunca cambia la configuración física. Compilar `bomba.spec.cpp` con C++17 y las definiciones `TEST_ENABLED`, `MANUAL_ENABLED` y `ACTIVE_LEVEL`. Se verificaron cinco combinaciones en un contenedor temporal con GCC: ambas funciones deshabilitadas, prueba sola, manual solo y ambas con polaridades LOW y HIGH.

Comprueban duraciones inválidas, límite de 30 minutos, rechazo de simultaneidad, parada idempotente, vencimiento, llamada antigua del temporizador y fallo al programarlo. No simulan concurrencia real de FreeRTOS, arranque eléctrico ni compilación con las bibliotecas completas de ESP32.

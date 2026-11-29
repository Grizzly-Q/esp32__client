# Fase 2: monitoreo para alertas

## Flujo

El servidor mantiene el interés mediante `MonitoringService.subscribeReadings(sensorId, controllerId, callback, intervalMs)`. No necesita un usuario mirando la aplicación. Para este equipo se usa el controlador `2` y los sensores `4`, `6`, `5` y `9`, según la configuración de fase 1.

El ESP32 recibe las mismas órdenes `monitoring.start` que ya utiliza el monitoreo de usuarios. Confirma cada orden con `monitoring.ack` e indica el intervalo aplicado. Aunque se soliciten 1000 ms, estos drivers tienen un mínimo de 2000 ms; el servidor admite esa frecuencia más lenta. Las lecturas incluyen el ID de la orden y una secuencia creciente, que vuelve a cero al aceptar una orden nueva.

El servidor renueva la orden mientras hay interesados; el ESP32 nunca mantiene indefinidamente una orden sin renovación. Al vencer el plazo, recibir `monitoring.stop`, perder la conexión o fallar la confirmación, vuelve al muestreo normal. Los identificadores de órdenes deben ser UUID v4 y los intervalos y duraciones deben ser enteros válidos. La reconexión recupera el interés interno desde el servidor; reiniciar el servidor requiere que el módulo de reglas vuelva a suscribirse.

## Historial y evaluación

`monitoring.reading` no escribe cada muestra rápida en la base. El envío HTTP histórico independiente continúa aproximadamente cada 30 segundos y toma una muestra de la caché; por eso no debe interpretarse que todo monitoreo rápido implica ausencia total de registros históricos.

La comparación con umbrales y la creación de notificaciones pertenecen al módulo de alertas del servidor. La suscripción no implementa esas reglas, ni garantiza lecturas durante desconexiones.

## Prueba de aceptación pendiente de placa

1. Completar Wi-Fi, compilar y cargar la versión actual; verificar la fase 1.
2. Crear una suscripción interna desde un servicio NestJS para el sensor deseado, sin abrir la aplicación como espectador.
3. Comprobar `monitoring.ack` aceptado y lecturas en el callback durante más de 60 segundos; las renovaciones deben mantener el flujo.
4. Añadir otro interesado y cancelar solo uno: el flujo debe continuar. Al cancelar el último, debe detenerse el modo rápido.
5. Desconectar la red y restablecerla: no deben entregarse valores inventados durante el corte y el servidor debe volver a solicitar el sensor al reconectar.
6. Verificar que solo el POST periódico agrega muestras al historial, no cada lectura rápida.

Las pruebas automáticas del servidor simulan concesiones y mensajes; no sustituyen esta prueba ni verifican Wi-Fi, TLS o el driver físico.

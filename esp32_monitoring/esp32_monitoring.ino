#include <Arduino.h>
#include "sensores.h"
#include "comunicacion.h"
#include "bomba.h"

/** Prepara la bomba apagada antes de iniciar los sensores y la comunicación. */
void setup() {
  Serial.begin(115200);
  initializePump();
  initializeSensors();
  Serial.println("Lectura local iniciada; preparando conexion con el servidor.");
  initializeCommunication();
}

/** Muestra las lecturas y atiende continuamente la comunicación. */
void loop() {
  processSensors();
  processCommunication();
  delay(10);
}

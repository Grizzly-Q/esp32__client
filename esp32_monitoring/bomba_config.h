#pragma once
#include <Arduino.h>

// Con el cableado probado, HIGH corresponde al encendido y LOW al reposo de la bomba.
// El comportamiento durante el arranque eléctrico del ESP32 aún debe verificarse.
constexpr bool PUMP_TEST_ENABLED = true;
constexpr bool PUMP_MANUAL_ENABLED = true;
// El servidor debe tener una configuración por humedad explícitamente activada.
constexpr bool PUMP_AUTOMATIC_ENABLED = true;
// Límite local inicial; el servidor debe aplicar el mismo máximo al integrarse.
constexpr unsigned PUMP_MAX_MANUAL_MINUTES = 30;
constexpr int PUMP_RELAY_PIN = 23;
constexpr int PUMP_ACTIVE_LEVEL = HIGH;  // Encendido HIGH y reposo LOW.

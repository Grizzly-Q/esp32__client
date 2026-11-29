#pragma once
#include <Arduino.h>

// Configuración habilitada por solicitud del usuario: GPIO23, encendido LOW y apagado HIGH.
// Estos datos se toman como correctos para desarrollar; no implican una prueba física realizada.
constexpr bool PUMP_TEST_ENABLED = true;
constexpr bool PUMP_MANUAL_ENABLED = true;
// El servidor debe tener una configuración por humedad explícitamente activada.
constexpr bool PUMP_AUTOMATIC_ENABLED = true;
// Límite local inicial; el servidor debe aplicar el mismo máximo al integrarse.
constexpr unsigned PUMP_MAX_MANUAL_MINUTES = 30;
constexpr int PUMP_RELAY_PIN = 23;
constexpr int PUMP_ACTIVE_LEVEL = LOW;  // Encendido LOW y apagado HIGH.

#include <Arduino.h>
#include <esp_timer.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "bomba.h"
#include "bomba_config.h"

namespace {
esp_timer_handle_t timer = nullptr;
bool running = false;
bool ready = false;
int64_t stopAtUs = 0;
SemaphoreHandle_t pumpMutex = nullptr;

/** El temporizador de ESP-IDF apaga la salida incluso si el bucle está esperando la red. */
void automaticStop(void*) {
  if (!pumpMutex || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return;
  // Una llamada anterior encolada no debe apagar una prueba iniciada después.
  if (running && esp_timer_get_time() >= stopAtUs) {
    digitalWrite(PUMP_RELAY_PIN, PUMP_ACTIVE_LEVEL == LOW ? HIGH : LOW);
    running = false;
  }
  xSemaphoreGive(pumpMutex);
}
}

void initializePump() {
  if (!PUMP_TEST_ENABLED || !GPIO_IS_VALID_OUTPUT_GPIO(PUMP_RELAY_PIN) ||
      (PUMP_ACTIVE_LEVEL != LOW && PUMP_ACTIVE_LEVEL != HIGH) ||
      PUMP_RELAY_PIN == 4 || PUMP_RELAY_PIN == 18 || PUMP_RELAY_PIN == 19) {
    Serial.println("Prueba de bomba deshabilitada: confirmar pin y nivel del rele.");
    return;
  }
  digitalWrite(PUMP_RELAY_PIN, PUMP_ACTIVE_LEVEL == LOW ? HIGH : LOW);
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  pumpMutex = xSemaphoreCreateMutex();
  if (!pumpMutex) {
    Serial.println("No se pudo preparar la sincronizacion: bomba deshabilitada.");
    return;
  }
  esp_timer_create_args_t args = {};
  args.callback = automaticStop;
  args.name = "apagado-bomba";
  ready = esp_timer_create(&args, &timer) == ESP_OK;
  if (!ready) Serial.println("No se pudo preparar el apagado: bomba deshabilitada.");
}

bool testPump() {
  if (!ready || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return false;
  if (running) {
    xSemaphoreGive(pumpMutex);
    return false;
  }
  stopAtUs = esp_timer_get_time() + 3000000;
  if (esp_timer_start_once(timer, 3000000) != ESP_OK) {
    xSemaphoreGive(pumpMutex);
    return false;
  }
  // El temporizador queda programado antes de activar la salida.
  running = true;
  digitalWrite(PUMP_RELAY_PIN, PUMP_ACTIVE_LEVEL);
  xSemaphoreGive(pumpMutex);
  Serial.println("Salida de bomba activada por un maximo de tres segundos.");
  return true;
}

bool stopPump() {
  if (!ready || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return false;
  esp_timer_stop(timer);
  digitalWrite(PUMP_RELAY_PIN, PUMP_ACTIVE_LEVEL == LOW ? HIGH : LOW);
  running = false;
  xSemaphoreGive(pumpMutex);
  return true;
}

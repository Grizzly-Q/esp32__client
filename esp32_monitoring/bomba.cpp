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
bool endedNaturally = false;
bool ready = false;
int64_t stopAtUs = 0;
SemaphoreHandle_t pumpMutex = nullptr;
static_assert(PUMP_MAX_MANUAL_MINUTES > 0 && PUMP_MAX_MANUAL_MINUTES <= 30,
              "El limite manual debe estar entre 1 y 30 minutos.");

/** El temporizador de ESP-IDF apaga la salida incluso si el bucle está esperando la red. */
void automaticStop(void*) {
  if (!pumpMutex || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return;
  // Una llamada anterior encolada no debe apagar una activación iniciada después.
  if (running && esp_timer_get_time() >= stopAtUs) {
    digitalWrite(PUMP_RELAY_PIN, PUMP_ACTIVE_LEVEL == LOW ? HIGH : LOW);
    running = false;
    endedNaturally = true;
  }
  xSemaphoreGive(pumpMutex);
}

/** Programa el apagado antes de activar la salida; serializa pruebas y riegos manuales. */
bool startTimedPump(uint64_t durationUs) {
  if (!ready || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return false;
  if (running) {
    xSemaphoreGive(pumpMutex);
    return false;
  }
  stopAtUs = esp_timer_get_time() + static_cast<int64_t>(durationUs);
  if (esp_timer_start_once(timer, durationUs) != ESP_OK) {
    xSemaphoreGive(pumpMutex);
    return false;
  }
  running = true;
  endedNaturally = false;
  digitalWrite(PUMP_RELAY_PIN, PUMP_ACTIVE_LEVEL);
  xSemaphoreGive(pumpMutex);
  return true;
}
}

void initializePump() {
  if ((!PUMP_TEST_ENABLED && !PUMP_MANUAL_ENABLED && !PUMP_AUTOMATIC_ENABLED) || !GPIO_IS_VALID_OUTPUT_GPIO(PUMP_RELAY_PIN) ||
      (PUMP_ACTIVE_LEVEL != LOW && PUMP_ACTIVE_LEVEL != HIGH) ||
      PUMP_RELAY_PIN == 4 || PUMP_RELAY_PIN == 18 || PUMP_RELAY_PIN == 19) {
    Serial.println("Bomba deshabilitada: confirmar pin, polaridad y permisos de prueba/manual.");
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
  else Serial.println("Bomba preparada y apagada; temporizador local disponible.");
}

bool testPump() {
  if (!PUMP_TEST_ENABLED || !startTimedPump(3000000)) return false;
  Serial.println("Salida de bomba activada por un maximo de tres segundos.");
  return true;
}

bool startManualPump(uint32_t durationMinutes) {
  if (!PUMP_MANUAL_ENABLED || durationMinutes < 1 || durationMinutes > PUMP_MAX_MANUAL_MINUTES)
    return false;
  // La conversión se realiza en 64 bits para no desbordar los microsegundos.
  if (!startTimedPump(static_cast<uint64_t>(durationMinutes) * 60ULL * 1000000ULL)) return false;
  Serial.printf("Salida de riego manual activada durante %lu minutos.\n", static_cast<unsigned long>(durationMinutes));
  return true;
}

bool stopPump() {
  if (!ready || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return false;
  esp_timer_stop(timer);
  digitalWrite(PUMP_RELAY_PIN, PUMP_ACTIVE_LEVEL == LOW ? HIGH : LOW);
  if (running) endedNaturally = false;
  running = false;
  xSemaphoreGive(pumpMutex);
  return true;
}

bool startAutomaticPump(uint32_t durationMinutes) {
  if (!PUMP_AUTOMATIC_ENABLED || durationMinutes < 1 || durationMinutes > PUMP_MAX_MANUAL_MINUTES)
    return false;
  if (!startTimedPump(static_cast<uint64_t>(durationMinutes) * 60ULL * 1000000ULL)) return false;
  Serial.printf("Salida de riego automatico activada durante %lu minutos.\n", static_cast<unsigned long>(durationMinutes));
  return true;
}

bool isPumpRunning() {
  if (!ready || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return false;
  const bool result = running;
  xSemaphoreGive(pumpMutex);
  return result;
}

bool pumpEndedNaturally() {
  if (!ready || xSemaphoreTake(pumpMutex, portMAX_DELAY) != pdTRUE) return false;
  const bool result = endedNaturally;
  xSemaphoreGive(pumpMutex);
  return result;
}

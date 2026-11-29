#pragma once
#include <cassert>
#include <cstdint>

// Dobles de las APIs físicas: estas pruebas nunca acceden a GPIO ni a una placa.
constexpr int LOW = 0, HIGH = 1, OUTPUT = 2;
constexpr int pdTRUE = 1, ESP_OK = 0, portMAX_DELAY = 0;
inline int pinValue = -1;
inline int64_t clockUs = 0;
inline uint64_t programmedUs = 0;
inline bool failTimer = false;
inline bool failCreation = false;
inline void (*timerCallback)(void*) = nullptr;
struct SerialMock {
  void println(const char*) {}
  template<typename... Args> void printf(const char*, Args...) {}
};
inline SerialMock Serial;
inline void digitalWrite(int, int value) { pinValue = value; }
inline void pinMode(int, int) {}
using SemaphoreHandle_t = void*;
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return reinterpret_cast<void*>(1); }
inline int xSemaphoreTake(SemaphoreHandle_t, int) { return pdTRUE; }
inline void xSemaphoreGive(SemaphoreHandle_t) {}
using esp_timer_handle_t = void*;
struct esp_timer_create_args_t { void (*callback)(void*); const char* name; };
inline int64_t esp_timer_get_time() { return clockUs; }
inline int esp_timer_create(const esp_timer_create_args_t* args, esp_timer_handle_t* timer) {
  timerCallback = args->callback;
  *timer = reinterpret_cast<void*>(1);
  return failCreation ? -1 : ESP_OK;
}
inline int esp_timer_start_once(esp_timer_handle_t, uint64_t duration) {
  programmedUs = duration;
  return failTimer ? -1 : ESP_OK;
}
inline int esp_timer_stop(esp_timer_handle_t) { return ESP_OK; }
#define GPIO_IS_VALID_OUTPUT_GPIO(pin) ((pin) >= 0 && (pin) < 34)

#include "comunicacion.h"
#include "sensores.h"
#include "bomba.h"
#include "bomba_config.h"
#include <sys/time.h>
#include <Arduino.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <ctype.h>
#include "config.h"
#include "validar_configuracion.h"


namespace {

constexpr size_t SENSOR_COUNT = sizeof(SENSOR_CONFIGURATION) / sizeof(SENSOR_CONFIGURATION[0]);
static_assert(SENSOR_COUNT > 0 && SENSOR_COUNT <= 4, "Configurar entre uno y cuatro sensores.");
constexpr uint32_t NORMAL_INTERVAL_MS = 30000;
constexpr uint32_t MAX_LEASE_MS = 60000;

/** Estado local; las concesiones se miden con millis(), independientemente de NTP. */
struct SensorState {
  bool live = false;
  bool hasValue = false;
  double value = 0;
  uint32_t sampledAt = 0;
  uint32_t leaseUntil = 0;
  uint32_t intervalMs = NORMAL_INTERVAL_MS;
  uint32_t sequence = 0;
  String requestId;
  String readingId;
  String measuredAt;
};

SensorState sensors[SENSOR_COUNT];
WebSocketsClient channel;
SemaphoreHandle_t cacheMutex;
String authorizationHeader;
String bootId;
uint32_t readingCounter = 0;
wl_status_t ultimoEstadoWifi = WL_IDLE_STATUS;
bool horaInformada = false;
uint32_t ultimoAvisoEspera = 0;
// Conserva el fin pendiente en RAM hasta que el servidor confirme su persistencia.
String manualOperationId;
bool manualOperationFinished = false;
String manualFinishReason;
uint32_t lastManualNotification = 0;

/** Compara plazos cortos y soporta el desbordamiento de millis(). */
bool reached(uint32_t now, uint32_t deadline) {
  return static_cast<int32_t>(now - deadline) >= 0;
}

/** Encuentra únicamente sensores configurados para esta placa. */
int sensorIndex(const String& id) {
  for (size_t index = 0; index < SENSOR_COUNT; index++) if (id == SENSOR_CONFIGURATION[index].id) return static_cast<int>(index);
  return -1;
}

/** Obtiene hora UTC; una hora desconocida se omite y nunca se inventa. */
String utcNow() {
  time_t epoch = time(nullptr);
  if (epoch < 1700000000) return String();
  struct tm utc;
  gmtime_r(&epoch, &utc);
  char text[25];
  strftime(text, sizeof(text), "%Y-%m-%dT%H:%M:%SZ", &utc);
  return String(text);
}

/** Crea un identificador de arranque aleatorio para no reutilizar lecturas después de reiniciar. */
String createBootId() {
  uint8_t bytes[16];
  esp_fill_random(bytes, sizeof(bytes));
  char text[33];
  for (size_t index = 0; index < sizeof(bytes); index++) snprintf(text + index * 2, 3, "%02x", bytes[index]);
  return String(text);
}

/** Vuelve al muestreo normal sin alterar las últimas lecturas almacenadas en caché. */
void stopLive(size_t index) {
  sensors[index].live = false;
  sensors[index].requestId = String();
  sensors[index].intervalMs = NORMAL_INTERVAL_MS;
}

/** Comprueba la forma UUID v4 de las órdenes sin convertir el identificador. */
bool validRequestId(const String& id) {
  if (id.length() != 36 || id[14] != '4' || (id[19] != '8' && id[19] != '9' && id[19] != 'a' && id[19] != 'b' && id[19] != 'A' && id[19] != 'B')) return false;
  for (size_t i = 0; i < 36; i++) {
    if (i == 8 || i == 13 || i == 18 || i == 23) { if (id[i] != '-') return false; }
    else if (!isxdigit(static_cast<unsigned char>(id[i]))) return false;
  }
  return true;
}

/** Reserva un identificador hasta su vencimiento; rechaza si la caché está llena. */
bool reservePumpRequest(const String& id, int64_t expiresAt, int64_t nowMs) {
  struct Entry { String id; int64_t expiresAt = 0; };
  static Entry recent[16];
  int freeIndex = -1;
  for (int i = 0; i < 16; i++) {
    if (recent[i].expiresAt > nowMs && recent[i].id.equalsIgnoreCase(id)) return false;
    if (recent[i].expiresAt <= nowMs && freeIndex < 0) freeIndex = i;
  }
  if (freeIndex < 0) return false;
  recent[freeIndex].id = id;
  recent[freeIndex].expiresAt = expiresAt;
  return true;
}

/** Procesa monitoreo y pruebas de bomba; rechaza órdenes de activación vencidas o duplicadas. */
void onWebSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) {
    Serial.println("WebSocket conectado; esperando autenticacion del servidor.");
    return;
  }
  if (type == WStype_ERROR) {
    stopPump();
    for (size_t index = 0; index < SENSOR_COUNT; index++) stopLive(index);
    Serial.println("Error de WebSocket; revisar red, servidor, TLS y credencial.");
    return;
  }
  if (type == WStype_DISCONNECTED) {
    stopPump();
    Serial.println("Conexion en vivo desconectada; se intentara reconectar.");
    for (size_t index = 0; index < SENSOR_COUNT; index++) stopLive(index);
    return;
  }
  if (type != WStype_TEXT) return;
  if (length > 2048) { Serial.println("Mensaje WebSocket demasiado grande."); return; }
  JsonDocument message;
  if (deserializeJson(message, payload, length)) { Serial.println("Mensaje WebSocket JSON invalido."); return; }
  const String kind = message["type"] | "";
  if (kind == "irrigation.finished.ack") {
    const String id = message["requestId"] | "";
    if (manualOperationFinished && id == manualOperationId) {
      manualOperationId = String();
      manualOperationFinished = false;
    }
    return;
  }
  if (kind == "irrigation.start" || kind == "irrigation.stop") {
    const String id = message["requestId"] | "";
    if (!validRequestId(id)) return;
    const bool stopping = kind == "irrigation.stop";
    bool accepted = false;
    if (stopping) {
      // Tras reiniciar se admite confirmar salida apagada para reconciliar el historial.
      accepted = (!manualOperationId.length() || manualOperationId == id) && stopPump();
    } else if (manualOperationId == id) {
      accepted = !manualOperationFinished && isPumpRunning();
    } else if (!manualOperationId.length()) {
      const String mode = message["mode"] | "Manual";
      const uint32_t minutes = message["durationMinutes"] | 0U;
      const int64_t expiresAt = message["expiresAt"] | int64_t(0);
      timeval now;
      gettimeofday(&now, nullptr);
      const int64_t nowMs = int64_t(now.tv_sec) * 1000 + now.tv_usec / 1000;
      if ((mode == "Manual" || mode == "Automatico") && message["durationMinutes"].is<uint32_t>() && minutes >= 1 && minutes <= PUMP_MAX_MANUAL_MINUTES && now.tv_sec >= 1700000000 && expiresAt > nowMs && expiresAt <= nowMs + 10000 && reservePumpRequest(id, expiresAt, nowMs)) {
        accepted = mode == "Automatico" ? startAutomaticPump(minutes) : startManualPump(minutes);
        if (accepted) { manualOperationId = id; manualOperationFinished = false; }
      }
    }
    JsonDocument ack;
    ack["type"] = "irrigation.ack";
    ack["requestId"] = id;
    ack["action"] = stopping ? "stop" : "start";
    ack["accepted"] = accepted;
    if (stopping && accepted) ack["reason"] = manualOperationId == id && pumpEndedNaturally() ? "finished" : "cancelled";
    String packet;
    serializeJson(ack, packet);
    if (!channel.sendTXT(packet) && accepted) stopPump();
    return;
  }
  if (kind == "pump.test" || kind == "pump.stop") {
    const String requestId = message["requestId"] | "";
    const int duration = message["durationSeconds"] | -1;
    const int64_t expiresAt = message["expiresAt"] | int64_t(0);
    timeval now;
    gettimeofday(&now, nullptr);
    const int64_t nowMs = int64_t(now.tv_sec) * 1000 + now.tv_usec / 1000;
    const bool stopping = kind == "pump.stop";
    const bool valid = validRequestId(requestId) &&
      (stopping ? duration == 0 : (now.tv_sec >= 1700000000 && duration == 3 && expiresAt > nowMs && expiresAt <= nowMs + 10000 && reservePumpRequest(requestId, expiresAt, nowMs)));
    const bool accepted = valid && (stopping ? stopPump() : (!manualOperationId.length() && testPump()));
    JsonDocument ack;
    ack["type"] = "pump.ack";
    ack["requestId"] = requestId;
    ack["accepted"] = accepted;
    ack["state"] = accepted ? (stopping ? "off" : "on") : "rejected";
    String response;
    serializeJson(ack, response);
    if (!channel.sendTXT(response)) stopPump();
    return;
  }
  if (kind == "monitoring.ready") {
    Serial.println("Conexion en vivo autenticada y lista.");
    return;
  }
  if (kind != "monitoring.start" && kind != "monitoring.stop") return;
  const String sensorId = message["sensorId"] | "";
  const String requestId = message["requestId"] | "";
  const int index = sensorIndex(sensorId);
  if (kind == "monitoring.stop") {
    if (index >= 0 && validRequestId(requestId)) stopLive(index);
    return;
  }

  const uint32_t requested = message["intervalMs"] | 0U;
  const uint32_t duration = message["durationSeconds"] | 0U;
  const uint32_t minimum = index >= 0 ? SENSOR_CONFIGURATION[index].minimumIntervalMs : 30000;
  const uint32_t applied = requested > minimum ? requested : minimum;
  const bool accepted = index >= 0 && validRequestId(requestId) && message["intervalMs"].is<uint32_t>() && message["durationSeconds"].is<uint32_t>() && requested >= 1000 && requested <= 10000 && applied <= 30000 && duration > 0 && duration <= MAX_LEASE_MS / 1000 && sensorAvailable(SENSOR_CONFIGURATION[index].id);

  JsonDocument ack;
  ack["type"] = "monitoring.ack";
  ack["sensorId"] = sensorId;
  ack["requestId"] = requestId;
  ack["accepted"] = accepted;
  if (accepted) ack["intervalMs"] = applied;
  String response;
  serializeJson(ack, response);
  Serial.printf("Monitoreo: sensor %s, solicitado %lu ms, aceptado: %s, aplicado %lu ms.\n",
                sensorId.c_str(), static_cast<unsigned long>(requested), accepted ? "si" : "no", static_cast<unsigned long>(applied));
  const bool sent = channel.sendTXT(response);
  if (!sent) {
    // No continuar un flujo cuya orden nueva no pudo confirmarse al servidor.
    if (index >= 0) stopLive(index);
    Serial.println("No se pudo enviar la confirmacion; monitoreo detenido.");
  }
  if (!accepted || !sent) return;
  sensors[index].requestId = requestId;
  sensors[index].intervalMs = applied;
  sensors[index].sequence = 0;
  sensors[index].leaseUntil = millis() + duration * 1000U;
  sensors[index].live = true;
}

/** Copia la caché; las lecturas rápidas no modifican la frecuencia de escritura histórica. */
String historicalPayload() {
  JsonDocument document;
  JsonArray readings = document["readings"].to<JsonArray>();
  xSemaphoreTake(cacheMutex, portMAX_DELAY);
  for (size_t index = 0; index < SENSOR_COUNT; index++) {
    if (!sensors[index].hasValue) continue;
    JsonObject reading = readings.add<JsonObject>();
    reading["sensorId"] = SENSOR_CONFIGURATION[index].id;
    reading["readingId"] = sensors[index].readingId;
    reading["value"] = sensors[index].value;
    if (sensors[index].measuredAt.length()) reading["measuredAt"] = sensors[index].measuredAt;
  }
  xSemaphoreGive(cacheMutex);
  if (readings.size() == 0) return String();
  String output;
  serializeJson(document, output);
  return output;
}

/**
 * Mantiene HTTPS periódico en otra tarea para no bloquear el canal de órdenes.
 * Reintenta el mismo JSON ante errores temporales; conserva sus identificadores.
 */
void normalSender(void*) {
  String pending;
  uint32_t nextAttempt = millis() + NORMAL_INTERVAL_MS;
  for (;;) {
    const uint32_t now = millis();
    if (WiFi.status() == WL_CONNECTED && time(nullptr) >= 1700000000 && reached(now, nextAttempt)) {
      if (!pending.length()) pending = historicalPayload();
      if (pending.length()) {
        NetworkClientSecure secure;
        secure.setCACert(ROOT_CA);
        HTTPClient http;
        http.setConnectTimeout(5000);
        http.setTimeout(5000);
        const String url = String("https://") + API_HOST + ":" + API_PORT + "/telemetry";
        if (http.begin(secure, url)) {
          http.addHeader("Content-Type", "application/json");
          http.addHeader("Authorization", String("Bearer ") + ESP32_CREDENTIAL);
          const int status = http.POST(pending);
          if (status == 200) {
            JsonDocument result;
            if (!deserializeJson(result, http.getString()) && result["received"].is<unsigned>() && result["inserted"].is<unsigned>() && result["duplicates"].is<unsigned>()) {
              Serial.printf("Telemetria aceptada: recibidas=%u, insertadas=%u, duplicadas=%u.\n",
                            result["received"].as<unsigned>(), result["inserted"].as<unsigned>(), result["duplicates"].as<unsigned>());
              pending = String();
            } else {
              // Conservar el lote permite reintentar sin duplicar lecturas ya aceptadas.
              Serial.println("Respuesta HTTP 200 sin confirmacion valida; se reintentara el mismo lote.");
            }
          }
          else if (status >= 400 && status < 500 && status != 429) {
            Serial.printf("Telemetría rechazada (%d): revisar clave, sensores y contrato.\n", status);
            pending = String();
          }
          else Serial.printf("Error temporal de telemetria (codigo %d).\n", status);
          http.end();
        } else Serial.println("No se pudo preparar la conexion HTTPS de telemetria.");
      } else Serial.println("Sin lecturas validas para enviar al historial.");
      nextAttempt = millis() + (pending.length() ? 5000 : NORMAL_INTERVAL_MS);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

}  // Los detalles de comunicación son privados de este módulo.

/** Inicializa Wi-Fi, TLS, NTP y tareas sin exponer las credenciales por Serial. */
void initializeCommunication() {
  if (String(WIFI_SSID).indexOf("CONFIGURAR") >= 0 || String(WIFI_PASSWORD).indexOf("CONFIGURAR") >= 0 || String(ROOT_CA).indexOf("-----BEGIN CERTIFICATE-----") < 0 || String(ESP32_CREDENTIAL).indexOf("CONFIGURAR") >= 0) {
    Serial.println("Completar config.h con Wi-Fi, credencial y certificado CA válidos.");
    for (;;) delay(1000);
  }
  for (size_t index = 0; index < SENSOR_COUNT; index++) {
    if (!validSensorId(SENSOR_CONFIGURATION[index].id)) {
      Serial.printf("Sensor en posicion %u: configurar un ID bigint positivo real en config.h.\n", static_cast<unsigned>(index + 1));
      for (;;) delay(1000);
    }
    if (SENSOR_CONFIGURATION[index].minimumIntervalMs < 2000 || SENSOR_CONFIGURATION[index].minimumIntervalMs > 30000 || !sensorAvailable(SENSOR_CONFIGURATION[index].id)) {
      Serial.printf("Sensor en posicion %u: revisar driver e intervalo (2000 a 30000 ms).\n", static_cast<unsigned>(index + 1));
      for (;;) delay(1000);
    }
    for (size_t other = 0; other < index; other++) {
      if (strcmp(SENSOR_CONFIGURATION[index].id, SENSOR_CONFIGURATION[other].id) == 0) {
        Serial.println("Cada sensor debe tener un identificador distinto.");
        for (;;) delay(1000);
      }
    }
  }
  cacheMutex = xSemaphoreCreateMutex();
  if (!cacheMutex) { Serial.println("No se pudo crear la caché."); for (;;) delay(1000); }
  bootId = createBootId();
  for (size_t index = 0; index < SENSOR_COUNT; index++) sensors[index].sampledAt = millis() - NORMAL_INTERVAL_MS;
  Serial.printf("Servidor configurado: %s:%u; sensores: %u.\n", API_HOST, API_PORT, static_cast<unsigned>(SENSOR_COUNT));
  Serial.println("Conectando Wi-Fi y esperando sincronizacion de hora NTP.");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  authorizationHeader = String("Authorization: Bearer ") + ESP32_CREDENTIAL;
  channel.beginSslWithCA(API_HOST, API_PORT, "/controllers/socket", ROOT_CA);
  channel.setExtraHeaders(authorizationHeader.c_str());
  channel.onEvent(onWebSocketEvent);
  channel.setReconnectInterval(5000);
  channel.enableHeartbeat(20000, 10000, 2);
  if (xTaskCreate(normalSender, "telemetria-normal", 12288, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("No se pudo iniciar HTTPS periódico."); for (;;) delay(1000);
  }
}

/** Atiende órdenes y toma lecturas físicas; un vencimiento local siempre desactiva el modo rápido. */
void processCommunication() {
  const wl_status_t estadoWifi = WiFi.status();
  if (estadoWifi != WL_CONNECTED) stopPump();
  if (estadoWifi != ultimoEstadoWifi) {
    ultimoEstadoWifi = estadoWifi;
    Serial.printf("Estado Wi-Fi: %d%s.\n", static_cast<int>(estadoWifi), estadoWifi == WL_CONNECTED ? " (conectado)" : " (sin conexion)");
    if (estadoWifi == WL_CONNECTED) Serial.printf("IP local: %s\n", WiFi.localIP().toString().c_str());
  }
  const bool horaLista = time(nullptr) >= 1700000000;
  if (horaLista && !horaInformada) { Serial.println("Hora NTP sincronizada; habilitando WebSocket."); horaInformada = true; }
  if (millis() - ultimoAvisoEspera >= 15000 && (estadoWifi != WL_CONNECTED || !horaLista)) {
    ultimoAvisoEspera = millis();
    Serial.println(estadoWifi != WL_CONNECTED ? "Esperando conexion Wi-Fi." : "Esperando sincronizacion NTP; WebSocket aun no inicia.");
  }
  if (WiFi.status() == WL_CONNECTED && time(nullptr) >= 1700000000) channel.loop();
  else for (size_t index = 0; index < SENSOR_COUNT; index++) stopLive(index);
  if (manualOperationId.length() && !manualOperationFinished && !isPumpRunning()) {
    manualOperationFinished = true;
    manualFinishReason = pumpEndedNaturally() ? "finished" : "cancelled";
    lastManualNotification = millis() - 2000;
  }
  if (manualOperationFinished && channel.isConnected() && millis() - lastManualNotification >= 2000) {
    JsonDocument done;
    done["type"] = "irrigation.finished";
    done["requestId"] = manualOperationId;
    done["reason"] = manualFinishReason;
    String packet;
    serializeJson(done, packet);
    channel.sendTXT(packet);
    lastManualNotification = millis();
  }
  for (size_t index = 0; index < SENSOR_COUNT; index++) {
    const uint32_t now = millis();
    if (sensors[index].live && reached(now, sensors[index].leaseUntil)) {
      Serial.printf("Concesion vencida para sensor %s; vuelve a frecuencia normal.\n", SENSOR_CONFIGURATION[index].id);
      stopLive(index);
    }
    const uint32_t normalMinimum = SENSOR_CONFIGURATION[index].minimumIntervalMs > NORMAL_INTERVAL_MS ? SENSOR_CONFIGURATION[index].minimumIntervalMs : NORMAL_INTERVAL_MS;
    const uint32_t interval = sensors[index].live ? sensors[index].intervalMs : normalMinimum;
    if (now - sensors[index].sampledAt < interval || !sensorAvailable(SENSOR_CONFIGURATION[index].id)) continue;
    sensors[index].sampledAt = now;
    float raw;
    if (!readSensorValue(SENSOR_CONFIGURATION[index].id, raw) || !isfinite(raw) || raw < -273.15 || raw > 99999.99) {
      xSemaphoreTake(cacheMutex, portMAX_DELAY);
      Serial.printf("Lectura invalida para sensor %s.\n", SENSOR_CONFIGURATION[index].id);
      sensors[index].hasValue = false;
      xSemaphoreGive(cacheMutex);
      continue;
    }
    const double value = round(static_cast<double>(raw) * 100.0) / 100.0;
    const String readingId = bootId + ":" + String(++readingCounter);
    const String measuredAt = utcNow();
    xSemaphoreTake(cacheMutex, portMAX_DELAY);
    sensors[index].value = value;
    sensors[index].readingId = readingId;
    sensors[index].measuredAt = measuredAt;
    sensors[index].hasValue = true;
    xSemaphoreGive(cacheMutex);
    // Se vuelve a comprobar el plazo después de leer el driver, que podría haber tardado.
    if (!sensors[index].live || reached(millis(), sensors[index].leaseUntil) || !channel.isConnected()) continue;
    JsonDocument live;
    live["type"] = "monitoring.reading";
    live["sensorId"] = SENSOR_CONFIGURATION[index].id;
    live["requestId"] = sensors[index].requestId;
    live["sequence"] = sensors[index].sequence++;
    live["readingId"] = readingId;
    live["value"] = value;
    if (measuredAt.length()) live["measuredAt"] = measuredAt;
    String packet;
    serializeJson(live, packet);
    channel.sendTXT(packet);
  }
}

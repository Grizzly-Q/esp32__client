#pragma once
#include "configuracion_tipos.h"
#include "certificado_raiz.h"

// Red Wi-Fi existente a la que se conectará la placa; el ESP32 no crea una red.
constexpr char WIFI_SSID[] = "CONFIGURAR_WIFI";
constexpr char WIFI_PASSWORD[] = "CONFIGURAR_PASSWORD";

// Dominio público sin protocolo, barra final ni rutas; HTTPS y WSS usan el puerto 443.
constexpr char API_HOST[] = "invernadero-api.jair77253.workers.dev";
constexpr uint16_t API_PORT = 443;

// Emitir esta credencial en el servidor y activar el controlador antes de conectarlo.
// No usar el JWT de una persona ni publicar este archivo cuando tenga secretos.
constexpr char ESP32_CREDENTIAL[] = "esp32_CONFIGURAR_CREDENCIAL";

// ID de temperatura verificado para el controlador 2 del Invernadero Demo 02.
// Al cambiar de equipo, verificar los cuatro ID; no son números de pines.
constexpr char ID_TEMPERATURA[] = "9";

// IDs del controlador 2: humedad ambiental, nivel de agua, suelo y temperatura.
// El DHT11 requiere al menos dos segundos entre lecturas.
constexpr char ID_HUMEDAD_AMBIENTAL[] = "4";
constexpr char ID_NIVEL_AGUA[] = "6";
constexpr char ID_HUMEDAD_SUELO[] = "5";
constexpr SensorConfiguration SENSOR_CONFIGURATION[] = {{ID_HUMEDAD_AMBIENTAL, 2000}, {ID_NIVEL_AGUA, 2000}, {ID_HUMEDAD_SUELO, 2000}, {ID_TEMPERATURA, 2000}};

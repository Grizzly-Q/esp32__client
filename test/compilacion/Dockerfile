# Herramientas aisladas y reutilizables; no incorpora el sketch ni credenciales privadas.
FROM node:24-bookworm-slim AS herramientas
RUN apt-get update -qq && apt-get install -y -qq curl ca-certificates python3 python3-serial \
    && rm -rf /var/lib/apt/lists/*
RUN curl -fsSL https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Linux_64bit.tar.gz \
    | tar -xz -C /usr/local/bin arduino-cli
RUN arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json \
    && arduino-cli core install esp32:esp32@4.0.0 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
RUN arduino-cli lib install "DHT sensor library@1.4.7" "Adafruit Unified Sensor@1.1.15" "WebSockets@2.7.2" "ArduinoJson@7.4.2"
ENTRYPOINT ["arduino-cli"]

# El contexto debe ser build/esp32-check, que contiene solo la copia sin secretos.
FROM herramientas AS verificar
COPY esp32_monitoring /sketch/esp32_monitoring
RUN arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all /sketch/esp32_monitoring

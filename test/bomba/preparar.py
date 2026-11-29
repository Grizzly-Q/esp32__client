"""Prepara una copia aislada del driver y dobles de ESP-IDF para pruebas nativas."""
from pathlib import Path
import shutil

root = Path(__file__).resolve().parents[2]
output = root / 'build' / 'bomba-tests'
output.mkdir(parents=True, exist_ok=True)
for name in ['bomba.cpp', 'bomba.h']:
    shutil.copyfile(root / 'esp32_monitoring' / name, output / name)
for name in ['mock.h', 'bomba.spec.cpp']:
    shutil.copyfile(Path(__file__).parent / name, output / name)
for name in ['Arduino.h', 'esp_timer.h', 'driver/gpio.h', 'freertos/FreeRTOS.h', 'freertos/semphr.h']:
    header = output / name
    header.parent.mkdir(parents=True, exist_ok=True)
    header.write_text('#include "mock.h"\n', encoding='utf-8')
# Solo se sustituye la configuración de la copia de pruebas, nunca la de la placa.
(output / 'bomba_config.h').write_text('''#pragma once
constexpr bool PUMP_TEST_ENABLED = TEST_ENABLED;
constexpr bool PUMP_MANUAL_ENABLED = MANUAL_ENABLED;
constexpr bool PUMP_AUTOMATIC_ENABLED = AUTOMATIC_ENABLED;
constexpr unsigned PUMP_MAX_MANUAL_MINUTES = 30;
constexpr int PUMP_RELAY_PIN = 23;
constexpr int PUMP_ACTIVE_LEVEL = ACTIVE_LEVEL;
''', encoding='utf-8')
print('Pruebas preparadas en build/bomba-tests; configuración física conservada.')

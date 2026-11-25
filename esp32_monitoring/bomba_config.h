#pragma once

// Habilitar únicamente después de comprobar el cableado y probar el relé con la bomba desconectada.
// D23 queda reservado para IN del relé; la polaridad debe verificarse antes de habilitar.
constexpr bool PUMP_TEST_ENABLED = false;
constexpr int PUMP_RELAY_PIN = 23;
constexpr int PUMP_ACTIVE_LEVEL = -1;  // Sustituir por LOW o HIGH según el módulo real.

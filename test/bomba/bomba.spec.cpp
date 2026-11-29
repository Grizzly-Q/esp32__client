#include "bomba.cpp"

/** Verifica el driver real con reloj, GPIO y temporizador simulados. */
int main() {
  initializePump();
  if (!PUMP_TEST_ENABLED && !PUMP_MANUAL_ENABLED && !PUMP_AUTOMATIC_ENABLED) {
    assert(!testPump());
    assert(!startManualPump(1));
    assert(!startAutomaticPump(1));
    assert(!stopPump());
    assert(pinValue == -1);
    return 0;
  }
  const int off = PUMP_ACTIVE_LEVEL == LOW ? HIGH : LOW;
  assert(pinValue == off);
  assert(!isPumpRunning());
  assert(!startManualPump(0));
  assert(!startManualPump(31));
  assert(!startManualPump(UINT32_MAX));
  assert(!startAutomaticPump(0));
  assert(!startAutomaticPump(31));
  assert(testPump() == PUMP_TEST_ENABLED);
  if (PUMP_TEST_ENABLED) {
    assert(programmedUs == 3000000);
    assert(pinValue == PUMP_ACTIVE_LEVEL);
    assert(isPumpRunning());
    assert(!testPump());
    assert(!startManualPump(1));
    assert(!startAutomaticPump(1));
    clockUs += 2999999;
    timerCallback(nullptr);
    assert(pinValue == PUMP_ACTIVE_LEVEL);
    clockUs++;
    timerCallback(nullptr);
    assert(pinValue == off);
    assert(!isPumpRunning());
    assert(pumpEndedNaturally());
  }
  assert(startManualPump(30) == PUMP_MANUAL_ENABLED);
  if (PUMP_MANUAL_ENABLED) {
    assert(programmedUs == 1800000000ULL);
    assert(!testPump());
    assert(!startManualPump(1));
    assert(!startAutomaticPump(1));
    assert(stopPump());
    assert(pinValue == off);
    assert(!pumpEndedNaturally());
    assert(startManualPump(1));
    // Una llamada antigua del temporizador no apaga el nuevo ciclo antes de su plazo.
    timerCallback(nullptr);
    assert(pinValue == PUMP_ACTIVE_LEVEL);
    clockUs += 60000000;
    timerCallback(nullptr);
    assert(pinValue == off);
  }
  assert(stopPump());
  assert(stopPump());
  assert(startAutomaticPump(1) == PUMP_AUTOMATIC_ENABLED);
  if (PUMP_AUTOMATIC_ENABLED) {
    assert(!startManualPump(1));
    assert(!testPump());
    clockUs += 60000000;
    timerCallback(nullptr);
    assert(pinValue == off);
    assert(pumpEndedNaturally());
  }
  failTimer = true;
  assert(!testPump());
  assert(!startManualPump(1));
  assert(!startAutomaticPump(1));
  assert(pinValue == off);
  return 0;
}

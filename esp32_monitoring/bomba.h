#pragma once
#include <stdint.h>

/** Prepara la salida apagada y su temporizador independiente de las esperas de red. */
void initializePump();

/** Solicita una prueba fija de tres segundos; devuelve false si está deshabilitada u ocupada. */
bool testPump();

/**
 * Inicia la salida durante una cantidad entera de minutos, con apagado local independiente de la red.
 * @param durationMinutes Duración entre 1 y el máximo definido en bomba_config.h.
 * @returns true si se programó el apagado y se activó la salida; false si está deshabilitada,
 * ocupada, la duración es inválida o falla el temporizador. No registra historial en el servidor.
 */
bool startManualPump(uint32_t durationMinutes);

/** Inicia un ciclo automático de 1 a 30 minutos; comparte la exclusión y el temporizador del manual. */
bool startAutomaticPump(uint32_t durationMinutes);

/** Apaga la salida configurada; devuelve false cuando no existe una configuración válida. */
bool stopPump();

/** Devuelve el estado de la salida bajo el mismo bloqueo del temporizador. */
bool isPumpRunning();

/** Indica si la última activación terminó por temporizador, sin certificar caudal físico. */
bool pumpEndedNaturally();

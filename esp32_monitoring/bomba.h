#pragma once

/** Prepara la salida apagada y su temporizador independiente de las esperas de red. */
void initializePump();

/** Solicita una prueba fija de tres segundos; devuelve false si está deshabilitada u ocupada. */
bool testPump();

/** Apaga la salida configurada; devuelve false cuando no existe una configuración válida. */
bool stopPump();

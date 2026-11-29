#pragma once
#include <stddef.h>
#include <string.h>

/** Comprueba un identificador bigint positivo sin convertirlo a número ni perder precisión. */
inline bool validSensorId(const char* id) {
  if (!id || id[0] < '1' || id[0] > '9') return false;
  const size_t length = strlen(id);
  if (length > 19) return false;
  for (size_t index = 1; index < length; index++)
    if (id[index] < '0' || id[index] > '9') return false;
  return length < 19 || strcmp(id, "9223372036854775807") <= 0;
}

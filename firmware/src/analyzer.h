#pragma once

#include <Arduino.h>
#include "config.h"

struct Analysis {
  unsigned long average = 0;
  unsigned long delta = 0;
  float stdev = 1.0f;
  bool changed = false;
};

Analysis analyzeSamples(const unsigned long *samples, uint8_t count, float threshold);

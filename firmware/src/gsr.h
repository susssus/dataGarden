#pragma once

#include <Arduino.h>
#include "config.h"

void gsrBegin();
bool gsrReady();
void gsrCopySamples(unsigned long *out, uint8_t count);
void gsrReset();

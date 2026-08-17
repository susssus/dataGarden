#include "gsr.h"

volatile unsigned long g_samples[kSampleSize];
volatile uint8_t g_index = 0;
volatile unsigned long g_lastMicros = 0;

void IRAM_ATTR gsrIsr() {
  if (g_index >= kSampleSize) {
    return;
  }
  const unsigned long now = micros();
  g_samples[g_index] = now - g_lastMicros;
  g_lastMicros = now;
  g_index++;
}

void gsrBegin() {
  pinMode(kGsrPin, INPUT);
  g_lastMicros = micros();
  attachInterrupt(digitalPinToInterrupt(kGsrPin), gsrIsr, RISING);
}

bool gsrReady() { return g_index >= kSampleSize; }

void gsrCopySamples(unsigned long *out, uint8_t count) {
  noInterrupts();
  for (uint8_t i = 0; i < count; i++) {
    out[i] = g_samples[i];
  }
  interrupts();
}

void gsrReset() {
  noInterrupts();
  g_index = 0;
  interrupts();
}

#include "scaler.h"

// First element is unused; remaining values are pitch classes 0–11.
static const int kChromatic[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
static const int kMajor[] = {0, 2, 4, 5, 7, 9, 11};
static const int kMinor[] = {0, 2, 3, 5, 7, 8, 10};
static const int kPenta[] = {0, 3, 5, 7, 10};
static const int kIndian[] = {0, 1, 4, 5, 8, 10};

static int snapToScale(int pc, const int *scale, int len) {
  for (int i = 0; i < len; i++) {
    if (pc <= scale[i]) {
      return scale[i];
    }
  }
  return scale[0] + 12;
}

int scaleNote(int note, ScaleId scale, int root) {
  int pc = note % 12;
  int octave = note / 12;
  int snapped = pc;

  switch (scale) {
  case ScaleId::Major:
    snapped = snapToScale(pc, kMajor, 7);
    break;
  case ScaleId::Minor:
    snapped = snapToScale(pc, kMinor, 7);
    break;
  case ScaleId::Pentatonic:
    snapped = snapToScale(pc, kPenta, 5);
    break;
  case ScaleId::Indian:
    snapped = snapToScale(pc, kIndian, 6);
    break;
  case ScaleId::Chromatic:
  default:
    snapped = snapToScale(pc, kChromatic, 12);
    break;
  }

  int out = snapped + 12 * octave + root;
  if (out < 0) {
    out = 0;
  }
  if (out > 127) {
    out = 127;
  }
  return out;
}

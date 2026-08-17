#include "analyzer.h"
#include <math.h>

Analysis analyzeSamples(const unsigned long *samples, uint8_t count, float threshold) {
  Analysis a;
  if (count < 2) {
    return a;
  }

  // Skip first period — interrupt timing on the first edge is often junk.
  unsigned long maxim = 0;
  unsigned long minim = 1000000;
  double sum = 0;
  double sumSq = 0;
  const uint8_t n = count - 1;

  for (uint8_t i = 1; i < count; i++) {
    const unsigned long v = samples[i];
    if (v > maxim) {
      maxim = v;
    }
    if (v < minim) {
      minim = v;
    }
    sum += v;
    sumSq += static_cast<double>(v) * v;
  }

  a.average = static_cast<unsigned long>(sum / n);
  double mean = sum / n;
  double var = sumSq / n - mean * mean;
  if (var < 1.0) {
    var = 1.0;
  }
  a.stdev = static_cast<float>(sqrt(var));
  if (a.stdev < 1.0f) {
    a.stdev = 1.0f;
  }
  a.delta = maxim - minim;
  a.changed = a.delta > static_cast<unsigned long>(a.stdev * threshold);
  return a;
}

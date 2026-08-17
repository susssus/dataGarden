#include "analyzer.h"
#include "config.h"
#include "gsr.h"
#include "midi_out.h"
#include "scaler.h"

#include <Adafruit_NeoPixel.h>

namespace {

Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

struct Voice {
  uint8_t note = 0;
  uint8_t velocity = 0;
  unsigned long offAt = 0;
};

Voice voices[kPolyphony];
int ccCurrent = 0;
int ccTarget = 0;
unsigned long ccNextMs = 0;
unsigned long ccPeriodMs = 8;

float threshold = kDefaultThreshold;
ScaleId scale = ScaleId::Pentatonic;
int root = 0;
int channel = kDefaultChannel;
int ccNumber = kDefaultCc;

void light(uint8_t r, uint8_t g, uint8_t b) {
  pixel.setPixelColor(0, pixel.Color(r, g, b));
  pixel.show();
}

void noteOn(int note, int velocity, unsigned long durationMs) {
  for (uint8_t i = 0; i < kPolyphony; i++) {
    if (voices[i].velocity != 0) {
      continue;
    }
    voices[i].note = static_cast<uint8_t>(note);
    voices[i].velocity = static_cast<uint8_t>(velocity);
    voices[i].offAt = millis() + durationMs;
    midiNoteOn(static_cast<uint8_t>(channel), voices[i].note, voices[i].velocity);
    return;
  }
}

void expireNotes() {
  const unsigned long now = millis();
  for (uint8_t i = 0; i < kPolyphony; i++) {
    if (voices[i].velocity == 0) {
      continue;
    }
    if (now < voices[i].offAt) {
      continue;
    }
    midiNoteOff(static_cast<uint8_t>(channel), voices[i].note);
    voices[i].velocity = 0;
  }
}

void rampCc() {
  if (ccCurrent == ccTarget) {
    return;
  }
  const unsigned long now = millis();
  if (now < ccNextMs) {
    return;
  }
  ccNextMs = now + ccPeriodMs;
  ccCurrent += (ccTarget > ccCurrent) ? 1 : -1;
  midiCc(static_cast<uint8_t>(channel), static_cast<uint8_t>(ccNumber),
         static_cast<uint8_t>(ccCurrent));
}

}  // namespace

void setup() {
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, HIGH);
  pixel.begin();
  pixel.setBrightness(40);
  light(0, 20, 40);

  Serial.begin(115200);
  delay(200);
  Serial.println("DataGarden GSR MIDI");

  pinMode(kPotPin, INPUT);
  gsrBegin();
  midiBegin();
  light(0, 40, 12);
}

void loop() {
  midiLoop();
  expireNotes();
  rampCc();

  if (kUseThresholdPot) {
    int raw = analogRead(kPotPin);
    threshold =
        kThresholdMin + (kThresholdMax - kThresholdMin) * (raw / 4095.0f);
  }

  if (!gsrReady()) {
    return;
  }

  unsigned long samples[kSampleSize];
  gsrCopySamples(samples, kSampleSize);
  gsrReset();

  Analysis a = analyzeSamples(samples, kSampleSize, threshold);
  if (!a.changed) {
    return;
  }

  int unscaled = map(static_cast<int>(a.average % 127), 0, 127, kNoteMin, kNoteMax);
  int note = scaleNote(unscaled, scale, root);
  int vel = map(static_cast<int>(a.delta % 127), 0, 127, 80, 110);
  int dur = 150 + map(static_cast<int>(a.delta % 127), 0, 127, 100, 2500);
  noteOn(note, vel, dur);

  ccTarget = static_cast<int>(a.delta % 127);
  ccPeriodMs = 3 + (dur % 100);

  light(20, 8, 40);
  Serial.printf("note=%d vel=%d cc=%d delta=%lu avg=%lu thr=%.2f\n", note, vel,
                ccTarget, a.delta, a.average, threshold);
}

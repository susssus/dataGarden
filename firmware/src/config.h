#pragma once

#include <Arduino.h>

// Adafruit Feather ESP32-S3 (product 5323). GPIO numbers, not silk labels.
// 555 OUT  -> GPIO 12 (silk A13 / D11 depending on revision)
// MIDI TX  -> GPIO 39 (silk TX) at 31250 baud
// Threshold pot (optional) -> A2 (GPIO 16)
// BOOT button (GPIO 0) can later open a settings menu.

constexpr int kGsrPin = 12;
constexpr int kMidiTxPin = 39;
constexpr int kPotPin = A2;
constexpr bool kUseThresholdPot = false;  // set true once a 10k pot is wired to A2

constexpr uint8_t kSampleSize = 10;
constexpr uint8_t kAnalyzeSize = kSampleSize - 1;
constexpr uint8_t kPolyphony = 5;

constexpr int kNoteMin = 36;  // C2
constexpr int kNoteMax = 96;  // C7
constexpr int kDefaultChannel = 1;
constexpr int kDefaultCc = 80;
constexpr float kThresholdMin = 1.61f;
constexpr float kThresholdMax = 3.71f;
constexpr float kDefaultThreshold = 1.7f;

enum class ScaleId : uint8_t {
  Chromatic = 0,
  Major,
  Minor,
  Pentatonic,
  Indian,
  Count
};

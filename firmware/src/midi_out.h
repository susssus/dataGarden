#pragma once

#include <Arduino.h>

void midiBegin();
void midiNoteOn(uint8_t channel, uint8_t note, uint8_t velocity);
void midiNoteOff(uint8_t channel, uint8_t note);
void midiCc(uint8_t channel, uint8_t cc, uint8_t value);
void midiLoop();

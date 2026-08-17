# DataGarden

DIY plant psychogalvanometer: two leaf probes → CMOS 555 → MIDI. Fork of the open MIDI Sprout / Biodata Feather circuit. Not PlantWave.

A spare **Raspberry Pi** can run the sensor today. The ESP32-S3 Feather is optional later for battery + BLE + Android.

## Raspberry Pi (use the spare one)

Keep the 555 analog front-end. The Pi timestamps pulses on a GPIO pin (pigpio, 1 µs) and emits MIDI. Same algorithm as `firmware/`.

**3.3 V only.** A bipolar 5 V 555 will kill the Pi. Use TLC555CP / LMC555 at 3.3 V.

| 555 | Pi header |
|---|---|
| VCC (pin 8), RESET (pin 4) | 3.3 V (pin 1) |
| GND (pin 1) | GND (pin 6) |
| OUT (pin 3) | **GPIO 17** (header pin 11) |
| TRIG+THRESH (2+6) tied, 4.7 nF to GND, electrodes + 100 kΩ as the timing resistors (see Cusumano schematic) | |

```bash
sudo apt update
sudo apt install python3-pip python3-pigpio pigpio python3-venv libasound2-dev python3-dev
sudo pigpiod
cd pi
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python3 gsr_midi.py --list
python3 gsr_midi.py --dummy          # test MIDI with no plant
python3 gsr_midi.py --gpio 17 --scale pentatonic --log ~/trials.csv --treatment baseline
```

MIDI out, pick one:

1. **Easiest** — class-compliant USB MIDI interface in the Pi’s USB port (`--list` then `--port`). Works on Pi 1–5. Ableton on a Mac: that same USB box into the Mac, or run [rtpmidid](https://github.com/davidmoreno/rtpmidid) on the Pi and add a network MIDI session in Audio MIDI Setup.
2. **DAWless jack** — add to `/boot/firmware/config.txt` (or `/boot/config.txt` on older images): `dtoverlay=midi-uart0`, reboot, then `--serial /dev/ttyAMA0`. TX is header pin 8 (GPIO 14) through 220 Ω into a Type A TRS / DIN. On Pi 3 this overlay steals Bluetooth.
3. **Headphones, no synth** — `sudo apt install fluidsynth fluid-soundfont-gm` and aconnect the DataGarden port into FluidSynth.

`--dummy` does not need GPIO. Use it to prove Ableton/synth routing before the 555 is wired.

The Feather is still the right plant-side box if you want battery isolation and an Android BLE app. The Pi then becomes the logger / RTP-MIDI hub. Until those parts arrive, the Pi *is* the instrument.

## Firmware — ESP32 (optional, later)

### Ours (this repo)

`firmware/` — PlatformIO project for **Adafruit Feather ESP32-S3** (product 5323). UART MIDI on the TX pin plus BLE MIDI named `DataGarden`.

```bash
cd firmware
pio run -t upload
pio device monitor
```

Arduino IDE alternative: copy `firmware/src/*` into a sketch, board **Adafruit Feather ESP32-S3**.

### Original (already-built .bin)

Sam Cusumano’s MIT firmware, including a prebuilt Feather ESP32-S3 binary:

- [Biodata Feather (ESP32-S3, BLE + USB + WiFi MIDI)](https://github.com/electricityforprogress/BiodataFeather)
- Direct `.bin`: [Biodata_Feather_ESP32_07.ino.adafruit_feather_esp32s3.bin](https://github.com/electricityforprogress/BiodataFeather/blob/master/Biodata_v007_ESP32S3/Biodata_Feather_ESP32_07.ino.adafruit_feather_esp32s3.bin)
- [Breadboard Arduino kit](https://github.com/electricityforprogress/BiodataSonificationBreadboardKit)
- [MIDI Sprout schematics](https://github.com/electricityforprogress/MIDIsprout)
- [electricityforprogress.com](https://electricityforprogress.com/)
- Flash a `.bin` in the browser: [Adafruit WebSerial ESPTool](https://adafruit.github.io/Adafruit_WebSerial_ESPTool/)

His Tindie kit is **sold out / discontinued**. Use the GitHub files and the shopping list below.

## Shopping carts

See [hardware/SHOPPING.md](hardware/SHOPPING.md). Two checkouts: Adafruit (board + battery + breadboard) and DigiKey FastAdd (555 + MIDI jack + passives). TENS pads from Amazon.

## Wiring (Feather ESP32-S3)

| 555 / MIDI | Feather pin |
|---|---|
| 555 VCC | 3.3V |
| 555 GND | GND |
| 555 OUT | **A13** (GPIO 12) |
| Electrodes | in the 555 timing network (see open schematic) |
| MIDI Type A tip (DIN pin 4) | 3.3V via 220 Ω (or 10 Ω) |
| MIDI Type A ring (DIN pin 5) | **TX** (GPIO 39) via 220 Ω |
| MIDI sleeve (DIN pin 2) | GND |

Full analog page: [BiodataFeather_ThroughHole_005](https://github.com/electricityforprogress/BiodataFeather/blob/master/BiodataFeather_ThroughHole_005.pdf) and the [breadboard kit PDF](https://github.com/electricityforprogress/BiodataSonificationBreadboardKit).

Power from LiPo while measuring. Dummy-load a 100 kΩ resistor across the electrode leads before attaching a plant.

## MIDI destinations

- **DAWless synth:** 3.5 mm Type A cable (or Type A → 5-pin DIN). Check [minimidi.world](https://minimidi.world).
- **Ableton:** USB MIDI interface on the DIN/TRS jack for now, or BLE MIDI on Mac. Native USB MIDI on this firmware is next.
- **Android:** pair BLE MIDI device `DataGarden` (MIDI Manager / many synth apps).

Algorithm (MIT, Electricity for Progress): note fires when `max − min > stdev × threshold` in a 10-sample pulse-width window. Default scale is pentatonic; CC 80 ramps with variability.

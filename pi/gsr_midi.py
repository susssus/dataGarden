#!/usr/bin/env python3
"""DataGarden on a spare Raspberry Pi.

Reads a 3.3 V CMOS 555 pulse on a GPIO pin (pigpio, 1 µs ticks), runs the
same change-detection algorithm as firmware/, and sends MIDI notes + CC80.

Examples:
  python3 gsr_midi.py --list
  sudo pigpiod
  python3 gsr_midi.py --gpio 17 --scale pentatonic
  python3 gsr_midi.py --serial /dev/ttyAMA0     # after dtoverlay=midi-uart0
  python3 gsr_midi.py --dummy                   # no plant, test the MIDI path
"""

from __future__ import annotations

import argparse
import csv
import sys
import threading
import time
from collections import deque
from datetime import datetime, timezone
from typing import Deque, List, Optional, Tuple

from gsr import (
    DEFAULT_THRESHOLD,
    POLYPHONY,
    SAMPLE_SIZE,
    analyze_samples,
    map_range,
    scale_note,
)

try:
    import mido
except ImportError:
    sys.stderr.write("Install: sudo apt install python3-pip && pip3 install mido python-rtmidi pyserial\n")
    raise


class MidiOut:
    def __init__(self, port_name: Optional[str], serial_path: Optional[str]) -> None:
        self._port = None
        self._serial = None
        if serial_path:
            import serial

            self._serial = serial.Serial(serial_path, baudrate=31250, timeout=0)
            print("UART MIDI on %s at 31250" % serial_path)
            return
        names = mido.get_output_names()
        if not names:
            raise SystemExit("No MIDI outputs. Plug in a USB MIDI interface, or use --serial /dev/ttyAMA0")
        chosen = port_name
        if chosen is None:
            chosen = names[0]
        elif chosen not in names:
            matches = [n for n in names if chosen.lower() in n.lower()]
            if not matches:
                raise SystemExit("Port %r not found. Have: %s" % (chosen, names))
            chosen = matches[0]
        self._port = mido.open_output(chosen)
        print("MIDI out: %s" % chosen)

    def send(self, msg: mido.Message) -> None:
        if self._port is not None:
            self._port.send(msg)
            return
        assert self._serial is not None
        self._serial.write(msg.bytes())

    def close(self) -> None:
        if self._port is not None:
            self._port.close()
        if self._serial is not None:
            self._serial.close()


class Voices:
    def __init__(self, midi: MidiOut, channel: int) -> None:
        self.midi = midi
        self.channel = channel
        self.slots: List[Optional[Tuple[int, float]]] = [None] * POLYPHONY
        self.lock = threading.Lock()

    def note_on(self, note: int, velocity: int, duration_s: float) -> None:
        with self.lock:
            for i, slot in enumerate(self.slots):
                if slot is None:
                    self.slots[i] = (note, time.time() + duration_s)
                    self.midi.send(
                        mido.Message("note_on", note=note, velocity=velocity, channel=self.channel)
                    )
                    return

    def expire(self) -> None:
        now = time.time()
        with self.lock:
            for i, slot in enumerate(self.slots):
                if slot is None:
                    continue
                note, off_at = slot
                if now >= off_at:
                    self.midi.send(mido.Message("note_on", note=note, velocity=0, channel=self.channel))
                    self.slots[i] = None


def run_dummy(midi: MidiOut, args: argparse.Namespace) -> None:
    voices = Voices(midi, args.channel - 1)
    print("Dummy mode: sending a pentatonic wander. Ctrl-C to stop.")
    i = 0
    notes = [48, 51, 53, 55, 58, 60, 63]
    try:
        while True:
            n = notes[i % len(notes)]
            voices.note_on(n, 90, 0.4)
            midi.send(mido.Message("control_change", control=args.cc, value=40 + (i * 7) % 60, channel=args.channel - 1))
            i += 1
            time.sleep(0.5)
            voices.expire()
    except KeyboardInterrupt:
        print("\nstop")


def run_gpio(midi: MidiOut, args: argparse.Namespace) -> None:
    try:
        import pigpio
    except ImportError:
        raise SystemExit("Need pigpio: sudo apt install python3-pigpio pigpio && sudo pigpiod")

    pi = pigpio.pi()
    if not pi.connected:
        raise SystemExit("pigpiod is not running. Start it with: sudo pigpiod")

    periods: Deque[int] = deque(maxlen=SAMPLE_SIZE)
    last_tick = [None]  # type: List[Optional[int]]
    lock = threading.Lock()
    voices = Voices(midi, args.channel - 1)
    cc_current = [0]
    writer = None
    csv_file = None
    if args.log:
        csv_file = open(args.log, "a", newline="")
        writer = csv.writer(csv_file)
        if csv_file.tell() == 0:
            writer.writerow(["utc", "avg_us", "delta_us", "stdev", "note", "vel", "cc", "treatment"])

    def on_edge(_gpio: int, level: int, tick: int) -> None:
        if level != 1:
            return
        prev = last_tick[0]
        last_tick[0] = tick
        if prev is None:
            return
        dt = pigpio.tickDiff(prev, tick)
        with lock:
            periods.append(int(dt))

    pi.set_mode(args.gpio, pigpio.INPUT)
    pi.set_pull_up_down(args.gpio, pigpio.PUD_OFF)
    cb = pi.callback(args.gpio, pigpio.RISING_EDGE, on_edge)
    print("Listening on BCM GPIO %d (555 OUT, 3.3 V only). Ctrl-C to stop." % args.gpio)

    try:
        while True:
            voices.expire()
            batch = None
            with lock:
                if len(periods) >= SAMPLE_SIZE:
                    batch = list(periods)
                    periods.clear()
            if batch:
                analysis = analyze_samples(batch, args.threshold)
                if analysis.changed:
                    unscaled = map_range(analysis.average % 127, 127, args.note_min, args.note_max)
                    note = scale_note(unscaled, args.scale, args.root)
                    vel = map_range(analysis.delta % 127, 127, 80, 110)
                    dur = 0.15 + map_range(analysis.delta % 127, 127, 100, 2500) / 1000.0
                    cc = analysis.delta % 127
                    voices.note_on(note, vel, dur)
                    cc_current[0] = cc
                    midi.send(
                        mido.Message(
                            "control_change",
                            control=args.cc,
                            value=cc,
                            channel=args.channel - 1,
                        )
                    )
                    line = "note=%d vel=%d cc=%d delta=%d avg=%d" % (
                        note,
                        vel,
                        cc,
                        analysis.delta,
                        analysis.average,
                    )
                    print(line)
                    if writer:
                        writer.writerow(
                            [
                                datetime.now(timezone.utc).isoformat(),
                                analysis.average,
                                analysis.delta,
                                "%.3f" % analysis.stdev,
                                note,
                                vel,
                                cc,
                                args.treatment,
                            ]
                        )
                        csv_file.flush()
            time.sleep(0.002)
    except KeyboardInterrupt:
        print("\nstop")
    finally:
        cb.cancel()
        pi.stop()
        if csv_file:
            csv_file.close()


def main() -> None:
    p = argparse.ArgumentParser(description="DataGarden plant GSR → MIDI on Raspberry Pi")
    p.add_argument("--list", action="store_true", help="list MIDI output ports and exit")
    p.add_argument("--dummy", action="store_true", help="send test notes, no GPIO")
    p.add_argument("--gpio", type=int, default=17, help="BCM pin for 555 OUT (default 17, header pin 11)")
    p.add_argument("--port", default=None, help="substring of MIDI port name")
    p.add_argument("--serial", default=None, help="raw UART MIDI device, e.g. /dev/ttyAMA0")
    p.add_argument("--scale", default="pentatonic", choices=["chromatic", "major", "minor", "pentatonic", "indian"])
    p.add_argument("--root", type=int, default=0)
    p.add_argument("--channel", type=int, default=1)
    p.add_argument("--cc", type=int, default=80)
    p.add_argument("--threshold", type=float, default=DEFAULT_THRESHOLD)
    p.add_argument("--note-min", type=int, default=36)
    p.add_argument("--note-max", type=int, default=96)
    p.add_argument("--log", default=None, help="append CSV trial log")
    p.add_argument("--treatment", default="", help="label stored in --log (water, shade, …)")
    args = p.parse_args()

    if args.list:
        print("MIDI outputs:")
        for name in mido.get_output_names():
            print("  ", name)
        return

    midi = MidiOut(args.port, args.serial)
    try:
        if args.dummy:
            run_dummy(midi, args)
        else:
            run_gpio(midi, args)
    finally:
        midi.close()


if __name__ == "__main__":
    main()

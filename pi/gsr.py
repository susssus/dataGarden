"""Pulse-width GSR analysis — same algorithm as firmware/ (MIDI Sprout lineage)."""

from __future__ import annotations

from dataclasses import dataclass
from math import sqrt
from typing import List, Sequence

SAMPLE_SIZE = 10
NOTE_MIN = 36
NOTE_MAX = 96
DEFAULT_THRESHOLD = 1.7
POLYPHONY = 5

SCALES = {
    "chromatic": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11],
    "major": [0, 2, 4, 5, 7, 9, 11],
    "minor": [0, 2, 3, 5, 7, 8, 10],
    "pentatonic": [0, 3, 5, 7, 10],
    "indian": [0, 1, 4, 5, 8, 10],
}


@dataclass
class Analysis:
    average: int
    delta: int
    stdev: float
    changed: bool


def analyze_samples(periods_us: Sequence[int], threshold: float = DEFAULT_THRESHOLD) -> Analysis:
    if len(periods_us) < 2:
        return Analysis(0, 0, 1.0, False)
    window = list(periods_us[1:])  # first edge is often junk
    maxim = max(window)
    minim = min(window)
    n = len(window)
    mean = sum(window) / n
    var = sum(v * v for v in window) / n - mean * mean
    if var < 1.0:
        var = 1.0
    stdev = sqrt(var)
    if stdev < 1.0:
        stdev = 1.0
    delta = maxim - minim
    return Analysis(int(mean), int(delta), stdev, delta > stdev * threshold)


def _snap(pc: int, scale: List[int]) -> int:
    for step in scale:
        if pc <= step:
            return step
    return scale[0] + 12


def scale_note(note: int, scale_name: str = "pentatonic", root: int = 0) -> int:
    scale = SCALES[scale_name]
    pc = note % 12
    octave = note // 12
    out = _snap(pc, scale) + 12 * octave + root
    return max(0, min(127, out))


def map_range(value: int, in_max: int, out_min: int, out_max: int) -> int:
    if in_max <= 0:
        return out_min
    t = max(0, min(in_max, value)) / float(in_max)
    return int(out_min + t * (out_max - out_min))

# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks and estimates on captured samples."""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np
import numpy.typing as npt


@dataclass(frozen=True)
class SequenceCheck:
    """Result of check_counter, as in firmware/core/src/capture_math.cpp."""

    errors: int
    first_error: int


def check_counter(
    samples: npt.ArrayLike, step: int = -1, bits: int = 8
) -> SequenceCheck:
    """Count samples that are not the previous one plus `step`, modulo 2**bits.

    The firmware test pattern is a PIO counter that decrements by one each
    sample. `first_error` is the index of the first bad sample, or 0 if none.
    """
    arr = np.asarray(samples).astype(np.int64)
    mask = (1 << bits) - 1
    if arr.size < 2:
        return SequenceCheck(0, 0)
    expected = (arr[:-1] + step) & mask
    bad = np.flatnonzero((arr[1:] & mask) != expected)
    if bad.size == 0:
        return SequenceCheck(0, 0)
    return SequenceCheck(int(bad.size), int(bad[0]) + 1)


def estimate_frequency(samples: npt.ArrayLike, sample_rate_hz: float) -> float:
    """Estimate the dominant frequency from the FFT peak, in Hz.

    Uses a Hann window and parabolic interpolation of the log magnitude.
    """
    x = np.asarray(samples, dtype=np.float64)
    if x.size < 8:
        raise ValueError("need at least 8 samples")
    x = x - x.mean()
    mag = np.abs(np.fft.rfft(x * np.hanning(x.size)))
    mag[0] = 0.0
    k = int(np.argmax(mag))
    if mag[k] == 0.0:
        raise ValueError("signal has no AC component")
    delta = 0.0
    if 0 < k < mag.size - 1:
        a, b, c = (np.log(max(float(v), 1e-300)) for v in mag[k - 1 : k + 2])
        denom = a - 2.0 * b + c
        if denom != 0.0:
            delta = 0.5 * (a - c) / denom
    return float((k + delta) * sample_rate_hz / x.size)


def estimate_sample_rate(
    samples: npt.ArrayLike, known_signal_hz: float, nominal_rate_hz: float
) -> float:
    """Infer the true sample rate from a capture of a sine at a known frequency.

    The nominal rate sets the apparent frequency; the ratio of known to apparent
    frequency scales it to the real rate. Valid while the signal stays below
    Nyquist at both rates.
    """
    apparent = estimate_frequency(samples, nominal_rate_hz)
    return nominal_rate_hz * known_signal_hz / apparent

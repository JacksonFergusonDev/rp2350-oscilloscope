# SPDX-License-Identifier: GPL-3.0-or-later
"""Command link to the scope firmware over a serial-like object."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Protocol

import numpy as np
import numpy.typing as npt

from scope_host.protocol import FrameHeader, ProtocolError, decode_samples, parse_header

SOURCES = ("adc", "pattern")


class SerialLike(Protocol):
    """The slice of pyserial's Serial that ScopeLink uses."""

    def read(self, size: int = ..., /) -> bytes:
        """Read up to size bytes."""
        ...

    def readline(self) -> bytes:
        """Read one line, including its newline."""
        ...

    def write(self, data: bytes, /) -> int | None:
        """Write bytes."""
        ...


class ScopeError(Exception):
    """The firmware replied `error ...`."""


class ScopeTimeoutError(ProtocolError):
    """The device did not answer in time."""


@dataclass(frozen=True)
class Capture:
    """A decoded capture."""

    header: FrameHeader
    samples: npt.NDArray[np.uint16]


class ScopeLink:
    """Send commands to the scope and read the replies."""

    def __init__(self, serial: SerialLike) -> None:
        self._s = serial

    def _send(self, command: str) -> None:
        self._s.write(f"{command}\n".encode("ascii"))

    def _read_line(self) -> str:
        raw = self._s.readline()
        if not raw.endswith(b"\n"):
            raise ScopeTimeoutError(f"timed out waiting for a line (got {raw!r})")
        return raw.decode("ascii", errors="replace").rstrip("\r\n")

    def _reply(self, command: str) -> str:
        self._send(command)
        line = self._read_line()
        if line == "error" or line.startswith("error "):
            raise ScopeError(f"{command!r}: {line}")
        return line

    def ping(self) -> None:
        """Check that the scope answers `pong`."""
        line = self._reply("ping")
        if line != "pong":
            raise ProtocolError(f"expected 'pong', got {line!r}")

    def info(self) -> dict[str, str]:
        """Return the key=value pairs from the `info` line."""
        line = self._reply("info")
        words = line.split()
        if not words or words[0] != "info":
            raise ProtocolError(f"expected an info line, got {line!r}")
        out: dict[str, str] = {}
        for word in words[1:]:
            key, sep, value = word.partition("=")
            if not sep or not key:
                raise ProtocolError(f"bad info field {word!r}")
            out[key] = value
        return out

    def set_rate(self, hz: int) -> int:
        """Request a sample rate and return the rate the firmware actually set."""
        line = self._reply(f"rate {int(hz)}")
        prefix = "ok rate="
        if not line.startswith(prefix) or not line[len(prefix) :].isdigit():
            raise ProtocolError(f"expected 'ok rate=<hz>', got {line!r}")
        return int(line[len(prefix) :])

    def set_source(self, name: str) -> None:
        """Select `adc` or `pattern` as the capture source."""
        if name not in SOURCES:
            raise ValueError(f"source must be one of {SOURCES}, not {name!r}")
        line = self._reply(f"source {name}")
        if line != "ok":
            raise ProtocolError(f"expected 'ok', got {line!r}")

    def set_phase(self, phase: int) -> None:
        """Select which half of the ADC clock period the bus is sampled in (0 or 1)."""
        if phase not in (0, 1):
            raise ValueError(f"phase must be 0 or 1, not {phase!r}")
        line = self._reply(f"phase {phase}")
        if line != "ok":
            raise ProtocolError(f"expected 'ok', got {line!r}")

    def capture(self, n: int) -> Capture:
        """Capture n samples and return the verified, decoded frame."""
        line = self._reply(f"capture {int(n)}")
        header = parse_header(line)
        if header.samples != n:
            raise ProtocolError(f"asked for {n} samples, header says {header.samples}")
        payload = self._s.read(header.bytes)
        if len(payload) != header.bytes:
            raise ScopeTimeoutError(
                f"timed out reading payload: got {len(payload)} of {header.bytes} bytes"
            )
        trailer = self._read_line()
        if trailer != "end":
            raise ProtocolError(f"expected 'end' after payload, got {trailer!r}")
        return Capture(header, decode_samples(header, payload))

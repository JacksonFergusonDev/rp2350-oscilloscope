# SPDX-License-Identifier: GPL-3.0-or-later
"""Wire format of the capture frame, mirroring firmware/core/src/protocol.cpp."""

from __future__ import annotations

import re
import zlib
from dataclasses import dataclass

import numpy as np
import numpy.typing as npt

U32_MAX = 0xFFFFFFFF
U8_MAX = 0xFF

_DEC = r"[0-9]+"
_HEX = r"[0-9a-fA-F]+"
_HEADER_RE = re.compile(
    rf"capture[ \t]+n=({_DEC})[ \t]+rate=({_DEC})[ \t]+bits=({_DEC})"
    rf"[ \t]+bytes=({_DEC})[ \t]+crc32=({_HEX})[ \t]*"
)


class ProtocolError(Exception):
    """The device sent something that breaks the wire format."""


class CrcMismatchError(ProtocolError):
    """The payload CRC does not match the header."""


@dataclass(frozen=True)
class FrameHeader:
    """Header of a capture frame."""

    samples: int
    sample_rate_hz: int
    bits: int
    bytes: int
    crc32: int

    @property
    def bytes_per_sample(self) -> int:
        """Return 1 for up to 8 bits, else 2."""
        return 1 if self.bits <= 8 else 2


def format_header(h: FrameHeader) -> str:
    """Format the header line, including its trailing newline."""
    return (
        f"capture n={h.samples} rate={h.sample_rate_hz} bits={h.bits} "
        f"bytes={h.bytes} crc32={h.crc32:08x}\n"
    )


def parse_header(line: str) -> FrameHeader:
    """Parse a header line (with or without its line ending), strictly.

    Raises
    ------
    ProtocolError
        If the fields are missing, extra, out of order or out of range.
    """
    m = _HEADER_RE.fullmatch(line.rstrip("\r\n"))
    if m is None:
        raise ProtocolError(f"bad capture header: {line!r}")
    n, rate, bits, nbytes = (int(m.group(i)) for i in range(1, 5))
    crc = int(m.group(5), 16)
    if max(n, rate, nbytes, crc) > U32_MAX or bits > U8_MAX:
        raise ProtocolError(f"capture header field out of range: {line!r}")
    return FrameHeader(n, rate, bits, nbytes, crc)


def verify_crc(header: FrameHeader, payload: bytes) -> None:
    """Check the payload length and CRC against the header."""
    if len(payload) != header.bytes:
        raise ProtocolError(
            f"payload is {len(payload)} bytes, header says {header.bytes}"
        )
    actual = zlib.crc32(payload) & U32_MAX
    if actual != header.crc32:
        raise CrcMismatchError(
            f"CRC mismatch: header {header.crc32:08x}, payload {actual:08x}"
        )


def decode_samples(header: FrameHeader, payload: bytes) -> npt.NDArray[np.uint16]:
    """Verify and decode the payload into an array of samples.

    The result is uint16 for every width, so analysis code handles one type.
    """
    if header.bits < 1 or header.bits > 16:
        raise ProtocolError(f"unsupported sample width: {header.bits} bits")
    if header.bytes != header.samples * header.bytes_per_sample:
        raise ProtocolError(
            f"header says {header.samples} samples of {header.bits} bits "
            f"in {header.bytes} bytes"
        )
    verify_crc(header, payload)
    if header.bytes_per_sample == 1:
        return np.frombuffer(payload, dtype=np.uint8).astype(np.uint16)
    return np.frombuffer(payload, dtype="<u2").astype(np.uint16)


def encode_samples(
    samples: npt.ArrayLike, bits: int, sample_rate_hz: int
) -> tuple[FrameHeader, bytes]:
    """Build a header and payload from samples (used by tests and simulators)."""
    arr = np.asarray(samples)
    payload = (
        arr.astype(np.uint8).tobytes() if bits <= 8 else arr.astype("<u2").tobytes()
    )
    header = FrameHeader(
        samples=int(arr.size),
        sample_rate_hz=sample_rate_hz,
        bits=bits,
        bytes=len(payload),
        crc32=zlib.crc32(payload) & U32_MAX,
    )
    return header, payload

# SPDX-License-Identifier: GPL-3.0-or-later
"""The scope-capture command."""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence
from datetime import UTC, datetime

import numpy as np
import serial
import serial.tools.list_ports

from scope_host.analysis import check_counter, estimate_frequency, estimate_sample_rate
from scope_host.link import Capture, ScopeError, ScopeLink
from scope_host.protocol import ProtocolError

RPI_VID = 0x2E8A
DEFAULT_SAMPLES = 262144


def find_port() -> str:
    """Return the one Raspberry Pi USB serial port, or raise if not exactly one."""
    ports = [p.device for p in serial.tools.list_ports.comports() if p.vid == RPI_VID]
    if len(ports) != 1:
        raise RuntimeError(
            f"found {len(ports)} Raspberry Pi USB serial ports {ports}; "
            "pass --port to choose one"
        )
    return ports[0]


def build_parser() -> argparse.ArgumentParser:
    """Build the argument parser."""
    p = argparse.ArgumentParser(prog="scope-capture", description=__doc__)
    p.add_argument("--port", help="serial port; auto-detected if there is only one")
    p.add_argument("--rate", type=int, metavar="HZ", help="sample rate to request")
    p.add_argument("--source", choices=("adc", "pattern"))
    p.add_argument(
        "--phase",
        type=int,
        choices=(0, 1),
        help="sample the bus while the ADC clock is low (0) or high (1)",
    )
    p.add_argument("-n", type=int, default=DEFAULT_SAMPLES, help="samples to capture")
    p.add_argument("--out", metavar="FILE.npz", help="save samples and metadata")
    p.add_argument(
        "--check-pattern", action="store_true", help="verify the decrementing counter"
    )
    p.add_argument(
        "--known-hz", type=float, help="known sine frequency, to infer the sample rate"
    )
    p.add_argument("--timeout", type=float, default=10.0, help="serial timeout in s")
    return p


def save_npz(path: str, cap: Capture, port: str, source: str | None) -> None:
    """Save samples and metadata."""
    h = cap.header
    np.savez(
        path,
        samples=cap.samples,
        n=h.samples,
        sample_rate_hz=h.sample_rate_hz,
        bits=h.bits,
        bytes=h.bytes,
        crc32=h.crc32,
        timestamp=datetime.now(UTC).isoformat(),
        port=port,
        source=source or "",
    )


def summarize(cap: Capture, args: argparse.Namespace) -> list[str]:
    """Return the summary lines for a capture."""
    h, s = cap.header, cap.samples
    lines = [
        f"{h.samples} samples, {h.bits} bits, {h.sample_rate_hz} Hz, CRC ok",
        f"min {int(s.min())}  max {int(s.max())}  mean {float(s.mean()):.2f}",
    ]
    if args.check_pattern:
        r = check_counter(s, -1, h.bits)
        verdict = "PASS" if r.errors == 0 else f"FAIL first at index {r.first_error}"
        lines.append(f"pattern check: {r.errors} errors ({verdict})")
    if s.size >= 8 and s.min() != s.max():
        lines.append(
            f"dominant frequency: {estimate_frequency(s, h.sample_rate_hz):.1f} Hz"
        )
        if args.known_hz:
            real = estimate_sample_rate(s, args.known_hz, h.sample_rate_hz)
            lines.append(
                f"estimated sample rate from {args.known_hz:g} Hz input: {real:.1f} Hz"
            )
    return lines


def main(argv: Sequence[str] | None = None) -> int:
    """Run the CLI and return the exit code."""
    args = build_parser().parse_args(argv)
    try:
        port = args.port or find_port()
        with serial.Serial(port, timeout=args.timeout) as ser:
            link = ScopeLink(ser)
            link.ping()
            if args.source:
                link.set_source(args.source)
            if args.phase is not None:
                link.set_phase(args.phase)
            if args.rate:
                actual = link.set_rate(args.rate)
                print(f"rate: requested {args.rate} Hz, actual {actual} Hz")
            cap = link.capture(args.n)
    except (ScopeError, ProtocolError, RuntimeError, serial.SerialException) as e:
        print(f"scope-capture: {e}", file=sys.stderr)
        return 1
    if args.out:
        save_npz(args.out, cap, port, args.source)
        print(f"saved {args.out}")
    for line in summarize(cap, args):
        print(line)
    if args.check_pattern and check_counter(cap.samples, -1, cap.header.bits).errors:
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

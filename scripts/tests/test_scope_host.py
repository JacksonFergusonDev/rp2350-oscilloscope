# SPDX-License-Identifier: GPL-3.0-or-later
import io
import zlib
from pathlib import Path

import numpy as np
import pytest
import serial.tools.list_ports

from scope_host import cli
from scope_host.analysis import check_counter, estimate_frequency, estimate_sample_rate
from scope_host.link import Capture, ScopeError, ScopeLink, ScopeTimeoutError
from scope_host.protocol import (
    CrcMismatchError,
    FrameHeader,
    ProtocolError,
    decode_samples,
    encode_samples,
    format_header,
    parse_header,
)


class FakeSerial:
    def __init__(self, reply: bytes) -> None:
        self.rx = io.BytesIO(reply)
        self.tx = b""

    def read(self, size: int = 1, /) -> bytes:
        return self.rx.read(size)

    def readline(self) -> bytes:
        return self.rx.readline()

    def write(self, data: bytes, /) -> int:
        self.tx += data
        return len(data)


def frame(samples: list[int] | np.ndarray, bits: int = 8, rate: int = 1000) -> bytes:
    h, payload = encode_samples(samples, bits, rate)
    return format_header(h).encode() + payload + b"end\n"


def test_header_round_trip_and_firmware_example() -> None:
    line = "capture n=262144 rate=120000000 bits=8 bytes=262144 crc32=0badf00d\n"
    h = parse_header(line)
    assert h == FrameHeader(262144, 120000000, 8, 262144, 0x0BADF00D)
    assert format_header(h) == line


@pytest.mark.parametrize(
    "line",
    [
        "",
        "capture n=1 rate=1 bits=8 bytes=1",
        "capture n=1 rate=1 bits=8 bytes=1 crc32=00 extra=1",
        "capture rate=1 n=1 bits=8 bytes=1 crc32=00",
        "capture n=-1 rate=1 bits=8 bytes=1 crc32=00",
        "capture n=1 rate=1 bits=256 bytes=1 crc32=00",
        "capture n=4294967296 rate=1 bits=8 bytes=1 crc32=00",
        "capture n=1 rate=1 bits=8 bytes=1 crc32=",
        "capture n=1 rate=1 bits=8 bytes=1 crc32=100000000",
        "pong",
    ],
)
def test_bad_headers(line: str) -> None:
    with pytest.raises(ProtocolError):
        parse_header(line)


def test_decode_8_and_10_bit() -> None:
    h, p = encode_samples([0, 1, 255], 8, 10)
    assert decode_samples(h, p).tolist() == [0, 1, 255]
    h, p = encode_samples([0, 1, 1023, 512], 10, 10)
    assert h.bytes == 8
    assert p[4:6] == b"\xff\x03"
    assert decode_samples(h, p).tolist() == [0, 1, 1023, 512]


def test_crc_mismatch_and_length() -> None:
    h, p = encode_samples([1, 2, 3], 8, 10)
    with pytest.raises(CrcMismatchError, match="CRC mismatch"):
        decode_samples(h, b"\x01\x02\x04")
    with pytest.raises(ProtocolError, match="payload is"):
        decode_samples(h, p[:2])
    assert h.crc32 == zlib.crc32(p)


def test_commands() -> None:
    s = FakeSerial(b"pong\ninfo fw=1 bits=8\nok rate=119999000\nok\nok\n")
    link = ScopeLink(s)
    link.ping()
    assert link.info() == {"fw": "1", "bits": "8"}
    assert link.set_rate(120_000_000) == 119999000
    link.set_source("pattern")
    link.set_phase(1)
    assert s.tx == b"ping\ninfo\nrate 120000000\nsource pattern\nphase 1\n"
    with pytest.raises(ValueError, match="source"):
        link.set_source("nope")
    with pytest.raises(ValueError, match="phase"):
        link.set_phase(2)


def test_error_reply() -> None:
    link = ScopeLink(FakeSerial(b"error bad rate\n"))
    with pytest.raises(ScopeError, match="bad rate"):
        link.set_rate(1)


def test_timeouts() -> None:
    with pytest.raises(ScopeTimeoutError):
        ScopeLink(FakeSerial(b"")).ping()
    with pytest.raises(ScopeTimeoutError, match="payload"):
        ScopeLink(FakeSerial(b"capture n=4 rate=1 bits=8 bytes=4 crc32=0\nab")).capture(
            4
        )


def test_capture_ok_and_bad_trailer() -> None:
    cap = ScopeLink(FakeSerial(frame([5, 4, 3, 2]))).capture(4)
    assert cap.samples.tolist() == [5, 4, 3, 2]
    assert cap.header.sample_rate_hz == 1000
    with pytest.raises(ProtocolError, match="end"):
        ScopeLink(FakeSerial(frame([1, 2])[:-4] + b"xxx\n")).capture(2)
    with pytest.raises(ProtocolError, match="asked for"):
        ScopeLink(FakeSerial(frame([1, 2]))).capture(3)


def test_capture_crc_mismatch() -> None:
    data = bytearray(frame([1, 2, 3, 4]))
    data[-6] ^= 0xFF
    with pytest.raises(CrcMismatchError):
        ScopeLink(FakeSerial(bytes(data))).capture(4)


def test_counter_wrap_and_errors() -> None:
    good = (np.arange(600) * -1 + 5) % 256
    assert check_counter(good).errors == 0
    assert check_counter([1, 0, 255, 254]).errors == 0
    bad = good.copy()
    bad[100] = (bad[100] + 3) % 256
    r = check_counter(bad)
    assert (r.errors, r.first_error) == (2, 100)
    ten = (np.arange(2000) * -1) % 1024
    assert check_counter(ten, bits=10).errors == 0
    assert check_counter(np.arange(10), step=1).errors == 0


def test_frequency_estimate() -> None:
    fs, f, n = 1_000_000.0, 12_345.6, 8192
    t = np.arange(n) / fs
    x = np.round(127 + 100 * np.sin(2 * np.pi * f * t + 0.3))
    assert estimate_frequency(x, fs) == pytest.approx(f, rel=1e-3)
    with pytest.raises(ValueError, match="AC"):
        estimate_frequency(np.full(64, 3), fs)


def test_sample_rate_estimate() -> None:
    true_fs, nominal, f, n = 990_000.0, 1_000_000.0, 50_000.0, 16384
    x = np.round(127 + 100 * np.sin(2 * np.pi * f * np.arange(n) / true_fs))
    assert estimate_sample_rate(x, f, nominal) == pytest.approx(true_fs, rel=1e-3)


def test_cli_summary_and_npz(tmp_path: Path) -> None:
    samples = (np.arange(256) * -1) % 256
    h, p = encode_samples(samples, 8, 1000)
    cap = Capture(h, decode_samples(h, p))
    args = cli.build_parser().parse_args(["--check-pattern", "--known-hz", "10"])
    text = "\n".join(cli.summarize(cap, args))
    assert "0 errors (PASS)" in text
    assert "CRC ok" in text
    out = tmp_path / "c.npz"
    cli.save_npz(str(out), cap, "/dev/fake", "pattern")
    with np.load(out) as z:
        assert z["samples"].tolist() == samples.tolist()
        assert int(z["sample_rate_hz"]) == 1000
        assert str(z["port"]) == "/dev/fake"


def test_find_port(monkeypatch: pytest.MonkeyPatch) -> None:
    class P:
        def __init__(self, device: str, vid: int | None) -> None:
            self.device, self.vid = device, vid

    monkeypatch.setattr(
        serial.tools.list_ports, "comports", lambda: [P("a", 0x2E8A), P("b", 1)]
    )
    assert cli.find_port() == "a"
    monkeypatch.setattr(serial.tools.list_ports, "comports", lambda: [])
    with pytest.raises(RuntimeError, match="--port"):
        cli.find_port()

# Scope host tools

Run `scope-capture` to grab a capture from the scope over USB, save it, and see a summary. It needs [uv](https://docs.astral.sh/uv/) and Python 3.13.

```sh
uv sync
uv run scope-capture --port /dev/tty.usbmodemXXXX --source pattern --check-pattern
uv run scope-capture --rate 120000000 -n 262144 --out capture.npz --known-hz 1000000
```

If you leave out `--port`, the tool uses the only Raspberry Pi USB serial device (VID 0x2E8A) and stops if there are none or several.

Options:

- `--rate HZ` requests a sample rate and prints the rate the firmware actually set.
- `--source adc|pattern` picks the capture source. The pattern source is a decrementing counter, and `--check-pattern` verifies it (exit code 2 on errors).
- `-n N` sets the sample count (default 262144).
- `--out FILE.npz` saves `samples` plus the header fields, timestamp, port and source.
- `--known-hz F` infers the real sample rate from a capture of a sine at a known frequency.

The wire format is defined in `firmware/core/include/scope/protocol.hpp`. The `scope_host` package has `protocol` (header parsing, CRC, decoding), `link` (the `ScopeLink` command wrapper, which works with any object that has `read`, `readline` and `write`), and `analysis` (counter check and frequency estimates).

Run the checks with `uv run --locked ruff format --check .`, `uv run --locked ruff check .`, `uv run --locked mypy` and `uv run --locked pytest -q`.

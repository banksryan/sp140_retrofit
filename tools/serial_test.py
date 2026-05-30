#!/usr/bin/env python3
"""End-to-end serial test for the paramotor firmware.

Opens the Nucleo's ST-LINK VCP, sends each command, and asserts that the
expected substring appears in the response within a timeout.

Usage:
    python3 tools/serial_test.py                # /dev/ttyACM0 @ 115200
    python3 tools/serial_test.py /dev/ttyACM1
"""

import sys
import time

try:
    import serial
except ImportError:
    sys.stderr.write(
        "error: pyserial not installed.\n"
        "       pip install --user pyserial\n"
    )
    sys.exit(2)


DEFAULT_PORT = "/dev/ttyACM0"
BAUD = 115200
TIMEOUT_PER_CMD_S = 2.0

TESTS = [
    # (name, command, substring we expect back)
    ("ping/pong",       "ping",    "pong"),
    ("version banner",  "version", "paramotor v0.1"),
    ("help list",       "help",    "commands:"),
    ("unknown cmd err", "frobnicate", "unknown command"),
]


def read_until(ser, needle: bytes, timeout: float) -> tuple[bool, bytes]:
    """Read from `ser` until `needle` appears in the stream or `timeout` elapses."""
    end = time.monotonic() + timeout
    buf = b""
    while time.monotonic() < end:
        chunk = ser.read(256)
        if chunk:
            buf += chunk
            if needle in buf:
                return True, buf
        else:
            time.sleep(0.01)
    return False, buf


def send_expect(ser, cmd: str, expect: str, timeout: float) -> tuple[bool, str]:
    ser.reset_input_buffer()
    ser.write((cmd + "\n").encode("ascii"))
    ser.flush()
    ok, raw = read_until(ser, expect.encode("ascii"), timeout)
    return ok, raw.decode("ascii", errors="replace")


def main() -> int:
    port = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_PORT
    print(f"opening {port} @ {BAUD} baud")

    try:
        ser = serial.Serial(port, BAUD, timeout=0.1)
    except serial.SerialException as e:
        print(f"FAIL: could not open {port}: {e}")
        return 2

    with ser:
        # Wait for the board to settle and dump the boot banner.
        time.sleep(0.4)
        ser.reset_input_buffer()

        fails = 0
        for name, cmd, expect in TESTS:
            ok, output = send_expect(ser, cmd, expect, TIMEOUT_PER_CMD_S)
            tag = "PASS" if ok else "FAIL"
            print(f"  [{tag}] {name}: sent {cmd!r}, expect {expect!r}")
            if not ok:
                fails += 1
                # Indent the raw output so it's obviously the device's reply.
                snippet = output.replace("\r", "").strip() or "<nothing received>"
                for line in snippet.splitlines() or [snippet]:
                    print(f"         | {line}")

    if fails:
        print(f"\n{fails} test(s) failed")
        return 1
    print("\nall tests passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())

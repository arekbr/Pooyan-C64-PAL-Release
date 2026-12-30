"""Boot the PAL cartridge and play through joystick port 2 in VICE."""

import argparse
import os
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
from contextlib import contextmanager, suppress
from pathlib import Path


PROGRAM = Path("build/pooyan")
FIRE, DOWN, UP = 16, 2, 1


class Monitor:
    """VICE binary monitor protocol v2, one outstanding command at a time."""

    def __init__(self, sock, stream):
        self.socket = sock
        self.stream = stream
        self.request = 0
        self.stopped = False
        self.hit = None

    def receive(self):
        header = self.stream.read(12)
        if len(header) != 12:
            raise RuntimeError("The VICE monitor closed the connection")
        marker, version, size, kind, error, request = struct.unpack("<BBIBBI", header)
        if (marker, version) != (2, 2) or error or size > 1_000_000:
            raise RuntimeError(f"Unexpected VICE response {kind:#x}, error {error:#x}")
        data = self.stream.read(size)
        if len(data) != size:
            raise RuntimeError("Truncated VICE response")
        if kind == 0x11 and data[4]:
            self.hit = data[:4]
            self.stopped = True
        return request, data

    def command(self, code, body=b""):
        self.request += 1
        self.socket.sendall(struct.pack("<BBIIB", 2, 2, len(body), self.request, code) + body)
        while True:
            request, data = self.receive()
            if request == self.request:
                return data

    def breakpoint(self, address, operation=4):
        return self.command(0x12, struct.pack("<HHBBBB", address, address, 1, 1, operation, 0))[:4]

    def advance(self, frames=1):
        for _ in range(frames):
            self.resume()

    def resume(self):
        self.stopped = False
        self.command(0xAA)
        while not self.stopped:
            self.receive()

    def read(self, address, size=1):
        # Bank 1 reads RAM under ROM without touching any I/O register.
        data = self.command(0x01, struct.pack("<BHHBH", 0, address, address + size - 1, 0, 1))
        if len(data) != size + 2:
            raise RuntimeError("Incomplete memory read")
        return data[2:]

    def joystick(self, button=0):
        self.command(0xA2, struct.pack("<HH", 1, 255 ^ button))


@contextmanager
def emulator(executable, image, log_path, *extra):
    with socket.socket() as reserve:
        reserve.bind(("127.0.0.1", 0))
        port = reserve.getsockname()[1]
    with tempfile.TemporaryDirectory() as work:
        image = shutil.copyfile(image, Path(work) / "game.crt")
        args = [
            executable,
            "-default",
            "-pal",
            "-warp",
            "+sound",
            "-raminitrandomchance",
            "0",
            "+easyflashcrtwrite",
            "-controlport2device",
            "37",
            "+autostart-delay-random",
            "-binarymonitor",
            "-binarymonitoraddress",
            f"ip4://127.0.0.1:{port}",
            *extra,
            "-cartcrt",
            str(image),
        ]
        with log_path.open("w") as log:
            process = subprocess.Popen(
                args,
                stdout=log,
                stderr=subprocess.STDOUT,
                env=dict(os.environ, XDG_CONFIG_HOME=work),
            )
            try:
                connection = None
                for _ in range(150):
                    if process.poll() is not None:
                        break
                    try:
                        connection = socket.create_connection(("127.0.0.1", port), timeout=1)
                        break
                    except OSError:
                        time.sleep(0.1)
                else:
                    raise RuntimeError("Timed out connecting to VICE")
                if connection is None:
                    raise RuntimeError("VICE exited before the monitor was ready")
                with connection as sock, sock.makefile("rb") as stream:
                    sock.settimeout(10)
                    monitor = Monitor(sock, stream)
                    try:
                        yield monitor
                    finally:
                        with suppress(OSError):
                            sock.sendall(struct.pack("<BBIIB", 2, 2, 0, 0, 0xBB))
            finally:
                try:
                    process.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


def labels(base):
    return {
        row.split()[2][1:]: int(row.split()[1], 16)
        for row in base.with_suffix(".lbl").read_text(encoding="ascii").splitlines()
    }


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def play(monitor, symbols, power_cycle):
    # Connect before resetting, so frame 1 always follows the same entry point.
    monitor.joystick()
    entry = monitor.breakpoint(symbols["main"])
    monitor.command(0xCC, bytes([power_cycle]))
    monitor.advance()
    require(monitor.hit == entry, "did not reach main")
    monitor.command(0x13, entry)
    frame = monitor.breakpoint(symbols["rirq_count"], operation=2)
    read = monitor.read
    port = monitor.joystick
    panel = 0xC000 + 29
    credits = {
        11: " DESIGN BY",
        12: "  TOKURO  ",
        13: " FUJIWARA ",
        15: " C64 PORT ",
        16: "BUILT WITH",
        17: " OSCAR64  ",
    }

    monitor.advance(250)
    require(read(0x1105, 2) == b"\x01\x00", "missing title screen")
    codes = {c: i for i, c in enumerate(" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ")}
    for row, text in credits.items():
        expected = bytes(codes[c] for c in text)
        require(read(panel + row * 40, 10) == expected, f"missing title credit {text.strip()!r}")
    port(FIRE)
    monitor.advance(6)
    port()
    monitor.advance(709)
    require(read(0x1105, 2) == b"\x03\x01" and read(0x110A) == b"\x04", "game did not start")
    require(read(0x1207, 2) == b"\x00\x03", "expected round one and three lives")
    for row in credits:
        require(read(panel + row * 40, 10) == bytes(10), f"credits left on row {row}")

    # The lift starts below the meat. Take it, lower the lift, then throw it.
    start = read(0x1142)[0]
    port(UP)
    monitor.advance(40)
    top = read(0x1142)[0]
    slot = symbols["f_ob"] + 22
    require(top < start and read(slot) == b"\x02", "failed to pick up the meat")
    port(DOWN)
    monitor.advance(50)
    require(read(0x1142)[0] > start, "lift did not move down")
    port(FIRE)
    monitor.advance(12)
    port()
    require(read(slot) == b"\x03", "meat did not leave the basket")
    monitor.command(0x13, frame)
    return read(0x0900, 0x800), read(0xC000, 1000)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vice", nargs="?", default="x64sc")
    args = parser.parse_args()
    symbols = labels(PROGRAM)
    with emulator(args.vice, PROGRAM.with_suffix(".crt"), Path("build/vice.log")) as monitor:
        cold = play(monitor, symbols, 1)
        warm = play(monitor, symbols, 0)
        require(cold == warm, "reset changed the round one screen")
    print("PAL boot, reset, credits, three lives, lift and meat throw passed")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError) as error:
        sys.exit(f"VICE: {error}")

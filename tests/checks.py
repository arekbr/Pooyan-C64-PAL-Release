"""Verify that each diagnostic rejects the intended fault in a copy of the build."""

from pathlib import Path
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import layout  # noqa: E402


def reject(reason, func, *args):
    try:
        func(*args)
    except ValueError as error:
        if reason in str(error):
            return
        raise
    sys.exit(f"missed error: {reason}")


def bad_listing(tool, asm, message, *args):
    with tempfile.TemporaryDirectory(dir="build") as directory:
        path = Path(directory) / "fault.asm"
        path.write_text(asm, encoding="utf-8")
        run = subprocess.run(
            [sys.executable, "-I", f"tests/{tool}.py", path, *args],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )
        if run.returncode != 1 or message not in run.stdout:
            sys.exit(f"{tool} did not report {message!r}\n{run.stdout}")


def replace(pattern, text, replacement):
    result, count = re.subn(pattern, replacement, text, count=1, flags=re.MULTILINE)
    if count != 1 or result == text:
        sys.exit(f"cannot inject fault for {pattern}")
    return result


def main():
    crt = Path("build/pooyan.crt").read_bytes()
    text = Path("build/pooyan.map").read_text(encoding="utf-8")
    asm = Path("build/pooyan.asm").read_text(encoding="utf-8")
    reject("wrong cartridge length", layout.cartridge, crt[:-1])
    # Make the second CHIP packet a duplicate of the first.
    reject(
        "invalid CHIP",
        layout.cartridge,
        crt[: 64 + 0x2010] + crt[64 : 64 + 0x2010] + crt[64 + 2 * 0x2010 :],
    )
    overflow = replace(r"^01 : 8000 .*", text, "01 : 8000 .. c001 (4001)")
    reject("bank 1 exceeds", layout.memory_map, overflow)
    objects = layout.memory_map(text)

    def wrong_target(match):
        return match[1] + f"{int(match[2], 16) + 1:04x}"

    jump = replace(r"^(01:\w{4} : 20 \w\w \w\w JSR \$)([89ab]\w{3})", asm, wrong_target)
    reject("jumps into the middle", layout.listing, jump, objects)
    bank = replace(r"(^b_tlo_klatka:[\s\S]*?LDA #\$)05", asm, r"\g<1>3f")
    reject("selects the wrong bank", layout.listing, bank, objects)
    port = replace(r"^(\w{4} : 85 01 __ STA \$01)", asm, r"05:\1")
    reject("writes $01", layout.listing, port, objects)

    used_x = replace(r"^(.* JSR .*\(romw\..*)$", asm, r"\1\n0000 : 9d 00 00 STA $0000,x")
    bad_listing("register_x", used_x, "after JSR romw")
    read_t = replace(r"^(romw:.*)$", asm, r"\1\n0000 : a5 43 __ LDA T0 + 0")
    bad_listing("temporaries", read_t, "may read uninitialised")
    bad_listing("zero_page", asm, "1 unsafe", "--drop-save")
    print("All nine cartridge, bank and register faults detected")


if __name__ == "__main__":
    main()

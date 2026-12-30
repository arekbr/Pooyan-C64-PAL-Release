"""Check the cartridge, memory map and bank switches in an Oscar64 build."""

from collections import defaultdict
from pathlib import Path
import re
import struct
import sys


WINDOW = 0x8000, 0xC000
AREAS = {
    "bss_02": (0x0200, 0x0314),
    "bss_03": (0x031A, 0x0400),
    "bss_dziura": (0x1A00, 0x1D00),
    "bss_c4": (0xC400, 0xC800),
    "bss_io": (0xD800, 0xE000),
}
INSTRUCTION = re.compile(
    r"(?:([0-9a-f]{2}):)?([0-9a-f]{4}) : (?:[0-9a-f_]{2} ){3}([A-Z]{3})\s*([^;]*)"
)
STORES = {"STA", "STX", "STY", "INC", "DEC", "ASL", "LSR", "ROL", "ROR"}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def cartridge(data):
    require(len(data) == 64 + 18 * 0x2010, "wrong cartridge length")
    require(
        data[:16] == b"C64 CARTRIDGE   " and data[16:20] == b"\0\0\0@" and data[22:24] == b"\0 ",
        "expected an EasyFlash header",
    )
    halves = {(n, addr) for n in range(9) for addr in (0x8000, 0xA000 if n else 0xE000)}
    for i in range(64, len(data), 0x2010):
        tag, size, kind, bank, addr, length = struct.unpack_from(">4sIHHHH", data, i)
        require(
            (tag, size, kind, length) == (b"CHIP", 0x2010, 0, 0x2000) and (bank, addr) in halves,
            f"invalid CHIP packet at file offset {i:#x}",
        )
        halves.remove((bank, addr))


def memory_map(text):
    sections, regions, banks, objects = {}, {}, {}, []
    group = None
    for line in text.splitlines():
        if line in ("sections", "regions", "objects", "banks", "objects by size"):
            group = line
        elif group == "sections":
            match = re.fullmatch(r"(\w+) - (\w+) : \w+, (\w+)", line)
            if match:
                sections[match[3]] = int(match[1], 16), int(match[2], 16)
        elif group == "regions":
            match = re.fullmatch(r"(\w+) - (\w+) : \w+, \w+, (\w+)", line)
            if match:
                regions[match[3]] = int(match[1], 16), int(match[2], 16)
        elif group == "objects":
            match = re.fullmatch(r"(--|\w\w):(\w+) - (\w+) : (\S+), \w+:(\S+)", line)
            if match:
                bank = None if match[1] == "--" else int(match[1], 16)
                objects.append((bank, int(match[2], 16), int(match[3], 16), match[4], match[5]))
        elif group == "banks":
            match = re.fullmatch(r"(\w\w) : (\w+) \.\. (\w+) \((\w+)\)", line)
            if match:
                bank, start, end, size = (int(value, 16) for value in match.groups())
                require(start == WINDOW[0] and end == start + size, f"inconsistent bank {bank}")
                banks[bank] = size

    require(set(banks) == set(range(9)), "expected banks 0 through 8")
    for bank, size in sorted(banks.items()):
        # Keep the last page of bank 0 free for the startup routine.
        limit = 0x4000 if bank else 0x3F00
        require(0 < size <= limit, f"bank {bank} exceeds {limit} bytes")
        print(f"Bank {bank}   {size:5d} bytes used   {limit - size:5d} bytes free")
    for name, bounds in AREAS.items():
        require(regions.get(name) == bounds, f"unexpected limits for {name}")
    require(regions.get("main") == (0x1E00, 0x8000), "resident RAM must span $1e00-$7fff")
    limits = dict.fromkeys(("code", "data", "bss"), regions["main"])
    limits.update(stack=(0x0400, 0x0800), startup=(0x0800, 0x0900))
    for name, (start, end) in limits.items():
        require(
            name in sections and start <= sections[name][0] <= sections[name][1] <= end,
            f"missing or misplaced section {name}",
        )

    by_bank = defaultdict(list)
    for bank, start, end, name, section in objects:
        if start == end:
            continue
        if bank is not None:
            require(
                bank in banks and WINDOW[0] <= start < end <= WINDOW[0] + banks[bank],
                f"{name} outside bank {bank}",
            )
            by_bank[bank].append((start, end, name))
            continue
        require(end <= WINDOW[0] or start >= WINDOW[1], f"{name} overlaps the cartridge")
        require(
            end <= 0x0900 or start >= 0x1E00 or 0x1A00 <= start < end <= 0x1D00,
            f"{name} overlaps game RAM",
        )
        require(end <= 0x0314 or start >= 0x031A, f"{name} overlaps the KERNAL vectors")
        require(
            end <= 0xD000 or start >= 0xE000 or section == "bss_io", f"{name} hidden behind I/O"
        )
    require(set(by_bank) == set(range(1, 9)), "missing bank objects")
    return by_bank


def listing(text, by_bank):
    """Use numeric targets. Several banks share each address in the listing."""
    targets = {name: (b, start) for b, group in by_bank.items() for start, _, name in group}
    name, wrap, selected, immediate = "", None, None, None
    pending, count, wrappers = set(), 0, 0
    for line in text.splitlines():
        label = re.match(r"([A-Za-z_]\w*):", line)
        if label:
            name = label[1]
            target = (
                name[:-5] if name.endswith("__far") else name[2:] if name.startswith("b_") else None
            )
            wrap = targets.get(target)
            selected = immediate = None
            if wrap:
                pending.add(name)
                wrappers += 1
            continue
        match = INSTRUCTION.match(line)
        if not match:
            continue
        bank = int(match[1], 16) if match[1] else None
        op, arg = match[3], match[4].strip()
        if bank is not None and op in STORES:
            require(arg not in ("$01", "$0001"), f"{name} writes $01 inside bank {bank}")
        if wrap:
            if op == "LDA":
                immediate = int(arg[2:], 16) if re.fullmatch(r"#\$[0-9a-f]{2}", arg) else None
            if op == "STA" and arg == "$de00" and selected is None:
                selected = immediate
                require(selected == wrap[0], f"{name} selects the wrong bank")
        address = re.search(r"\$([a-f0-9]{4})\b", arg)
        if not address or arg.startswith("#"):
            continue
        dest = int(address[1], 16)
        if not WINDOW[0] <= dest < WINDOW[1]:
            continue
        count += 1
        if bank is None:
            if name != "startup":
                require(
                    op == "JSR" and wrap == (selected, dest),
                    f"{name} invalid bank call to {dest:#06x}",
                )
                pending.discard(name)
            continue
        owner = next((item for item in by_bank[bank] if item[0] <= dest < item[1]), None)
        require(owner is not None, f"{name} references unallocated space in bank {bank}")
        if op == "JSR" or (op == "JMP" and owner[2] != name):
            require(dest == owner[0], f"{name} jumps into the middle of {owner[2]}")
    require(not pending, f"missing calls in {sorted(pending)}")
    require(count > 0 and wrappers > 0, "no bank calls checked")
    print(f"Checked {count} cartridge references and {wrappers} bank wrappers")


def check(base):
    cartridge(base.with_suffix(".crt").read_bytes())
    objects = memory_map(base.with_suffix(".map").read_text(encoding="utf-8"))
    listing(base.with_suffix(".asm").read_text(encoding="utf-8"), objects)


if __name__ == "__main__":
    try:
        check(Path(sys.argv[1]))
    except (OSError, ValueError) as error:
        sys.exit(f"layout: {error}")

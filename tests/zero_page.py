"""Check that the sound interrupt saves the zero-page bytes it writes."""

import re
import sys

stores = {"STA", "STX", "STY", "INC", "DEC", "ASL", "LSR", "ROL", "ROR"}
saved, written, label, previous = (set(), {}, None, None)
for line in open(sys.argv[1], encoding="utf-8", errors="replace"):
    m = re.match("([A-Za-z_]\\w*): ", line)
    if m:
        label = m.group(1)
    m = re.match(
        "(?:([0-9a-f]{2}):)?([0-9a-f]{4}) : ([0-9a-f]{2}) ([0-9a-f_]{2}) ([0-9a-f_]{2}) ([A-Z]{3})",
        line,
    )
    if not m:
        continue
    b, op, a1, a2, mn = (m.group(1), m.group(3), m.group(4), m.group(5), m.group(6))
    zp = int(a1, 16) if a1 != "__" and a2 == "__" else None
    if label in ("dzwiek_klatka", "b_dzwiek_klatka") and mn == "PHA" and (previous is not None):
        saved.add(previous)
    previous = zp if mn == "LDA" and op == "a5" else None
    if (
        (b == "08" or label == "b_dzwiek_klatka")
        and mn in stores
        and (zp is not None)
        and (
            op
            in ("85", "86", "84", "e6", "c6", "06", "46", "26", "66", "95", "94", "96", "f6", "d6")
        )
    ):
        written.setdefault(zp, set()).add(label)
if "--drop-save" in sys.argv:
    saved.discard(sorted(saved)[0])
asm = open(sys.argv[1], encoding="utf-8", errors="replace").read()
bank = int(re.search("STA \\$([0-9a-f]{2}) ; \\(bank_biezacy", asm).group(1), 16)
private = {int(a, 16) for a in re.findall("\\$([0-9a-f]{2}) ; \\(z_\\w+ \\+ 0\\)", asm)}
foreign, label = ({}, None)
for line in asm.splitlines():
    m = re.match("([A-Za-z_]\\w*): ", line)
    if m:
        label = m.group(1)
    m = re.match(
        "(?:([0-9a-f]{2}):)?[0-9a-f]{4} : [0-9a-f]{2} [0-9a-f]{2} __ [A-Z]{3} \\$([0-9a-f]{2}) ; \\((\\w+)",
        line,
    )
    if m and int(m.group(2), 16) in private and (m.group(1) != "08"):
        foreign.setdefault(m.group(3), set()).add(label)
# The wrapper restores the bank and the software stack pointer.
allowed = saved | private | {bank, 35, 36}
unsafe = {z: o for z, o in written.items() if z not in allowed}
print(
    "SID interrupt: %d zero-page bytes written, %d saved, %d unsafe %s"
    % (
        len(written),
        len(saved),
        len(unsafe),
        {"$%02x" % z: sorted(o) for z, o in unsafe.items()} if unsafe else "",
    )
)
if foreign:
    print("SID workspace referenced outside bank 8:", foreign)
sys.exit(1 if unsafe or foreign or (not saved) or (not written) else 0)

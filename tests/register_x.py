"""Look for a use of X after a call that can destroy it.

Check the linked game. Inlining changes register allocation in the wolf
attack routine. An isolated build can miss a lost LDX after romw()."""

import re
import sys

lines = open(sys.argv[1], encoding="utf-8", errors="replace").read().split("\n")
instruction = re.compile(
    "^(?:(\\w\\w):)?([0-9a-f]{4}) : (\\w\\w) (\\w\\w) (\\w\\w) ([A-Z]{3})\\s*(.*?)\\s*$"
)
proc = None
code = {}
label = re.compile("^(\\w+): ; (\\w+)\\(")
for number, line in enumerate(lines):
    m = label.match(line)
    if m:
        proc = m.group(1)
        code.setdefault(proc, [])
        continue
    m = instruction.match(line)
    if m and proc:
        code[proc].append((number + 1, m.group(6), m.group(7), m.group(2)))
SETS_X = {"LDX", "TAX", "TSX"}
CHANGES_X = SETS_X | {"INX", "DEX"}
USES_X = {"TXA", "STX", "INX", "DEX", "CPX", "TXS"}
clobbers = {name for name, body in code.items() if any((op in CHANGES_X for _, op, _, _ in body))}
changed = True
while changed:
    changed = False
    for name, body in code.items():
        if name not in clobbers and any(
            (
                op in ("JSR", "JMP")
                and (m := re.search("\\((\\w+)\\.", arg))
                and (m.group(1) != name)
                and (m.group(1) in clobbers)
                for _, op, arg, _ in body
            )
        ):
            clobbers.add(name)
            changed = True
selected = sys.argv[2:] or None
errors = 0
for name, body in code.items():
    for i, (number, op, arg, address) in enumerate(body):
        if op != "JSR":
            continue
        m = re.search("\\((\\w+)\\.", arg)
        if not m or m.group(1) not in clobbers or (selected and m.group(1) not in selected):
            continue
        zero = False
        for next_line, next_op, operand, pc in body[i + 1 :]:
            if next_op == "LDA":
                zero = operand.startswith("#$00")
            elif next_op == "BEQ" and zero:
                break
            elif next_op not in ("STA", "STY", "STX"):
                zero = False
            if next_op in SETS_X or next_op in ("RTS", "JMP", "RTI"):
                break
            if next_op == "JSR":
                break
            if next_op in USES_X or re.search(",x\\b", operand):
                print(
                    "%s: after JSR %s on line %d, %s %s uses X on line %d at $%s"
                    % (name, m.group(1), number, next_op, operand, next_line, pc)
                )
                errors += 1
                break
print(
    "%d routines, %d can change X, romw changes X: %s, %d unsafe uses"
    % (len(code), len(clobbers), "romw" in clobbers, errors)
)
sys.exit(2 if len(code) < 100 or "romw" not in clobbers else 1 if errors else 0)

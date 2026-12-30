"""Find paths that can read an uninitialised Oscar64 temporary.

At a join, keep every byte that may still be undefined on either path.
Propagate the write sets of called functions, including tail calls."""

import re
import sys

lines = open(sys.argv[1], encoding="utf-8", errors="replace").read().split("\n")
instruction = re.compile(
    "^(?:(\\w\\w):)?([0-9a-f]{4}) : (\\w\\w) (\\w\\w) (\\w\\w) ([A-Z]{3})\\s*(.*?)\\s*$"
)
label = re.compile("^([\\w:~@]+): ; ([\\w:]+)\\(")
BRANCHES = {"BEQ", "BNE", "BCC", "BCS", "BMI", "BPL", "BVC", "BVS"}
READS = {
    "LDA",
    "LDX",
    "LDY",
    "ADC",
    "SBC",
    "AND",
    "ORA",
    "EOR",
    "CMP",
    "CPX",
    "CPY",
    "BIT",
    "INC",
    "DEC",
    "ASL",
    "LSR",
    "ROL",
    "ROR",
}
WRITES = {"STA", "STX", "STY", "INC", "DEC", "ASL", "LSR", "ROL", "ROR"}
proc = None
code = {}
locations = {}
bank = {}
for number, line in enumerate(lines):
    m = label.match(line)
    if m:
        proc = m.group(1)
        code[proc] = []
        continue
    if line.startswith("----"):
        proc = None
        continue
    m = instruction.match(line)
    if not (m and proc):
        continue
    bk, address, b0, b1, b2, op, arg = m.groups()
    temp = int(b1, 16) if b1 != "__" and b2 == "__" and re.match("\\(?T\\d+ \\+ \\d", arg) else None
    code[proc].append((number + 1, op, arg, int(address, 16), temp, arg.startswith("(")))
    locations.setdefault((bk if int(address, 16) >= 32768 else None, int(address, 16)), proc)
    bank[proc] = bk


def target(arg):
    m = re.search("\\$([0-9a-f]{4})", arg)
    return int(m.group(1), 16) if m else None


def callee(name, arg):
    # The listing can label an address with a symbol from another bank.
    c = target(arg)
    if c is None:
        return None
    if c >= 32768 and bank[name] is None:
        return name[:-5] if name.endswith("__far") else name[2:] if name.startswith("b_") else None
    return locations.get((bank[name] if c >= 32768 else None, c))


clobbers = {
    name: {temp for _, op, _, _, temp, _ in body if temp is not None and op in WRITES}
    for name, body in code.items()
}
calls = {
    name: {
        w
        for _, op, arg, _, _, _ in body
        if op in ("JSR", "JMP") and (w := callee(name, arg)) and (w != name)
    }
    for name, body in code.items()
}
changed = True
while changed:
    changed = False
    for name in code:
        for w in calls[name]:
            d = clobbers.get(w, set()) - clobbers[name]
            if d:
                clobbers[name] |= d
                changed = True


def branch_taken(body, i):
    # A previous branch or a constant load may settle the condition.
    targets = {target(x[2]) for x in body if x[1] in BRANCHES or x[1] == "JMP"}
    j = i
    if body[i][1] in ("BCC", "BCS"):
        while j > 0 and body[j][3] not in targets:
            j -= 1
            if body[j][1] in ("BCC", "BCS"):
                return int(body[j][1] != body[i][1])
            if body[j][1] not in (
                "LDA",
                "LDX",
                "LDY",
                "STA",
                "STX",
                "STY",
                "TAX",
                "TAY",
                "TXA",
                "TYA",
            ):
                return None
        return None
    if body[i][1] not in ("BEQ", "BNE"):
        return None
    while j > 0 and body[j][3] not in targets:
        j -= 1
        if body[j][1] in ("STA", "STX", "STY"):
            continue
        if body[j][1] in ("BEQ", "BNE"):
            return int(body[j][1] != body[i][1])
        m = re.match("#\\$([0-9a-f]{2})", body[j][2])
        if body[j][1] in ("LDA", "LDX", "LDY") and m:
            return int((int(m.group(1), 16) == 0) == (body[i][1] == "BEQ"))
        return None


def uses_carry_only(body, i):
    # A ROL followed by LDA and AND #$01 only needs the carry bit.
    for j in range(i + 1, min(i + 8, len(body) - 1)):
        if body[j][4] == body[i][4]:
            return (
                body[j][1] == "LDA"
                and body[j + 1][1] == "AND"
                and body[j + 1][2].startswith("#$01")
            )
    return False


errors = reads = 0
for name, body in code.items():
    used = {temp for _, op, _, _, temp, _ in body if temp is not None}
    used |= {temp + 1 for _, _, _, _, temp, indirect in body if temp is not None and indirect}
    if not used:
        continue
    indices = {x[3]: i for i, x in enumerate(body)}
    incoming = {0: frozenset(used)}
    pending = [0]
    issues = {}
    while pending:
        i = pending.pop()
        undefined = set(incoming[i])
        number, op, arg, address, temp, indirect = body[i]
        if temp is not None and (op in READS or indirect):
            for q in [temp, temp + 1] if indirect else [temp]:
                if q in undefined and (not (op == "ROL" and uses_carry_only(body, i))):
                    issues[number] = (op, arg, q)
        if temp is not None and op in WRITES and (not indirect):
            undefined.discard(temp)
        if op == "JSR":
            undefined |= {q for q in clobbers.get(callee(name, arg), ()) if q < 83} & used
        following = []
        if op in BRANCHES:
            c = target(arg)
            s = branch_taken(body, i)
            following = ([i + 1] if s != 1 else []) + (
                [indices[c]] if c in indices and s != 0 else []
            )
        elif op == "JMP":
            c = target(arg)
            following = [indices[c]] if c in indices and (not arg.startswith("(")) else []
        elif op in ("RTS", "RTI", "BRK"):
            following = []
        else:
            following = [i + 1]
        for j in following:
            if j >= len(body):
                continue
            s = frozenset(undefined)
            if j not in incoming:
                incoming[j] = s
                pending.append(j)
            elif not s <= incoming[j]:
                incoming[j] |= s
                pending.append(j)
    reads += sum((1 for x in body if x[4] is not None and x[1] in READS))
    i = 0
    # Saving a caller's temporary on entry is allowed.
    prologue = set()
    while i + 1 < len(body) and (
        body[i][1] in ("SEC", "CLC", "LDY", "LDX", "SBC", "DEC", "TSX", "BCS")
        or (body[i][1] == "LDA" and body[i + 1][1] in ("STA", "PHA"))
    ):
        if body[i][1] == "LDA" and body[i][4] is not None:
            prologue.add(body[i][0])
        i += 2 if body[i][1] == "LDA" else 1
    for number, (op, arg, q) in sorted(issues.items()):
        if number in prologue:
            continue
        print("%s: line %d, %s %s may read uninitialised $%02x" % (name, number, op, arg, q))
        errors += 1
print("%d routines, %d temporary reads, %d unsafe reads" % (len(code), reads, errors))
sys.exit(2 if len(code) < 100 or reads < 500 else 1 if errors else 0)

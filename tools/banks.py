"""Place game modules in EasyFlash banks and generate calls across banks."""

from pathlib import Path
import re
import sys


SOURCE = Path("src/logic")
OUT = Path("build/gen")
TYPES = r"(?:void|u8|u16|s8)"
PROTOTYPE = re.compile(rf"^({TYPES})\s+(\w+)\((.*?)\);", re.M)
FUNCTION = re.compile(rf"^(?:__noinline\s+)?{TYPES}\s+(\w+)\s*\([^;{{]*\)\s*{{", re.M)


def read_layout():
    layout = {}
    for line in Path("src/c64/banki.tsv").read_text(encoding="utf-8").splitlines():
        fields = line.partition("#")[0].split()
        if not fields:
            continue
        module, bank = fields
        if module in layout or bank not in ("0", "1", "2", "3"):
            sys.exit(f"Invalid entry for {module} in banki.tsv")
        layout[module] = int(bank)
    return layout


def check_sources(files, layout, prototypes):
    sources = {}
    for path in files:
        module = path.name[:3]
        if module in sources:
            sys.exit(f"Duplicate module {module}")
        sources[module] = re.sub(
            r"/\*.*?\*/|//[^\n]*", "", path.read_text(encoding="utf-8"), flags=re.S
        )
    if sources.keys() != layout.keys():
        sys.exit(f"Module list differs from banki.tsv: {sorted(sources.keys() ^ layout.keys())}")

    definitions = {}
    for module, text in sources.items():
        for name in FUNCTION.findall(text):
            if name in definitions:
                sys.exit(f"Multiple definitions of {name}")
            definitions[name] = module
            if name not in prototypes and any(
                other != module and re.search(rf"\b{name}\b", code)
                for other, code in sources.items()
            ):
                sys.exit(f"Missing prototype for {name} in procedury.h")

        if not layout[module]:
            continue
        # Initialised static storage goes in ROM with the code that uses it.
        declaration = r"^(?:(?:static\s+)?|[ \t]+static\s+)(?:u8|u16|s8|char|unsigned|int)\s+(\w+)(?:\[[^\]]*\])*\s*="
        for match in re.finditer(declaration, text, re.M):
            name = match[1]
            writes = (
                rf"\b{name}\b(?:\[[^\]]*\])*\s*(?:=[^=]|[-+|&^]=|\+\+|--)|(?:\+\+|--)\s*{name}\b"
            )
            if re.search(writes, text[: match.start()] + text[match.end() :]):
                sys.exit(f"Write to ROM variable {name} in {module}")
        for name in re.findall(r"^const\s+\w+\s+(\w+)\s*(?:\[|=)", text, re.M):
            for other, code in sources.items():
                if layout[module] != layout[other] and re.search(rf"\b{name}\b", code):
                    sys.exit(f"{other} reads {name} from another bank ({module})")
    return {name: layout[module] for name, module in definitions.items() if name in prototypes}


def save(name, lines):
    path = OUT / name
    data = "\n".join(lines) + "\n"
    if not path.exists() or path.read_text(encoding="utf-8") != data:
        path.write_text(data, encoding="utf-8")


def emit_header(layout, functions):
    lines = [
        "#ifndef BANKI_GEN_H",
        "#define BANKI_GEN_H",
        "#if defined(BANKI_PRAWDZIWE) || !defined(MODUL)",
        "#define BANK_TEN 0",
    ]
    banks = sorted(set(layout.values()) - {0})
    for bank in banks:
        ids = sorted(int(m[1:]) for m, n in layout.items() if n == bank)
        lines += ["#elif " + " || ".join(f"MODUL == {i}" for i in ids), f"#define BANK_TEN {bank}"]
    lines += ["#else", "#define BANK_TEN 0", "#endif"]
    for i, bank in enumerate(banks):
        lines += [
            ("#elif" if i else "#if") + f" BANK_TEN == {bank}",
            f"#pragma code(bkod{bank})",
            f"#pragma data(bdane{bank})",
        ]
    lines += ["#endif", "#ifndef BANKI_PRAWDZIWE"]
    for bank in banks:
        lines.append(f"#if BANK_TEN != {bank}")
        for name in sorted(name for name, n in functions.items() if n == bank):
            lines.append(f"#define {name} {name}__far")
        lines.append("#endif")
    save("banki_gen.h", lines + ["#endif", "#endif"])


def emit_calls(functions, prototypes):
    # The caller and its target occupy the same $8000-$bfff window. Keep all
    # switching code in RAM, even when the target is small enough to inline.
    lines = [
        "#define BANKI_PRAWDZIWE",
        '#include "logic/pamiec.h"',
        '#include "logic/procedury.h"',
        '#include "c64/banki.h"',
        "#pragma optimize(push)",
        "#pragma optimize(noinline)",
    ]
    for name, bank in sorted(functions.items()):
        if not bank:
            continue
        result, args = prototypes[name]
        params = (
            "" if args == "void" else ", ".join(p.split()[-1].lstrip("*") for p in args.split(","))
        )
        call = f"{name}({params});"
        if result != "void":
            call = f"{result} r = " + call
        lines += [
            f"__noinline {result} {name}__far({args})",
            "{",
            "    u8 p = bank_biezacy;",
            f"    BANK_USTAW({bank});",
            f"    {call}",
            "    BANK_USTAW(p);",
        ]
        if result != "void":
            lines.append("    return r;")
        lines.append("}")
    save("banki_far.c", lines + ["#pragma optimize(pop)"])


def main():
    files = sorted(SOURCE.glob("m[0-9][0-9]_*.c"))
    layout = read_layout()
    header = (SOURCE / "procedury.h").read_text(encoding="utf-8")
    prototypes = {name: (typ, args.strip()) for typ, name, args in PROTOTYPE.findall(header)}
    functions = check_sources(files, layout, prototypes)
    OUT.mkdir(parents=True, exist_ok=True)
    emit_header(layout, functions)
    emit_calls(functions, prototypes)
    # Oscar64 resolves pragma compile relative to the file containing it.
    includes = []
    for path in files:
        module = path.name[:3]
        lines = [f"#define MODUL {int(module[1:])}"] if layout[module] else []
        save(f"b{module}.c", lines + [f'#include "logic/{path.name}"'])
        includes.append(f'#pragma compile("b{module}.c")')
    save("banki_lista.h", includes + ['#pragma compile("banki_far.c")'])
    print(f"{len(files)} modules, {len(functions)} entry points")


if __name__ == "__main__":
    main()

"""Compare the C64 sprite scheduler against a model of the eight hardware slots."""

import os
import re
import sys


CUTS = ((11, 15, 19, 23), (0, 24, 25, 28))
FRAMES, N = 400, 24
ATTRIBUTES = [0x40, 0x44, 0x80, 0xC0, 0x4A, 0x84, 0x47, 0x00]


def table(text, name):
    m = re.search(r"\b%s\[[^\]]*\]\s*=\s*\{(.*?)\};" % name, text, re.S)
    if not m:
        sys.exit("missing table %s" % name)
    return [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\b\d+\b", m.group(1))]


def screen_line(g, p):
    """Return the screen line or None if the row is hidden."""
    visible = [k for k in range(29) if k not in CUTS[g]]
    cy = [visible.index(k) if k in visible else 0xFF for k in range(29)]
    if not 0 <= p < 232:
        return None
    return None if cy[p // 8] == 0xFF else 8 * cy[p // 8] + p % 8


def check_geometry(lut):
    """Check scrolling speed and alignment next to the omitted rows."""
    errors = []
    for g in (0, 1):
        line = lut[256 * g : 256 * g + 256]
        for x in range(1, 256):
            if line[x] != 0xFF and not 0 <= line[x] - line[x - 1] <= 1:
                errors.append("g%d X=%d step %d" % (g, x, line[x] - line[x - 1]))
            if x > 2 and 0 < line[x] < 250 and line[x] == line[x - 1] == line[x - 2] and g == 0:
                errors.append("g%d X=%d stalls for three lines" % (g, x))
        cuts = [c for c in CUTS[g] if 2 < c < 27]
        for p in range(0, 232):
            ek = screen_line(g, p)
            if ek is None or p + 16 > 255 or line[p + 16] == 0xFF:
                continue
            delta = 50 + ek - line[p + 16]
            near_cut = any(8 * c - 16 <= p < 8 * c + 8 for c in cuts)
            if not (0 <= delta <= 6 if near_cut and g == 0 else delta == 0 or near_cut):
                errors.append(
                    "g%d line %d, background %d, sprite %d" % (g, p, 50 + ek, line[p + 16])
                )
    return errors


def h(values):
    return bytes(values).hex()


def main():
    text = open(sys.argv[1], encoding="utf-8").read()
    trace = [line.rstrip("\n") for line in open(sys.argv[2], encoding="utf-8", errors="replace")]
    expect_change = "--expect-change" in sys.argv
    start = table(text, "sprajt_kod_start")
    attributes = table(text, "sprajt_wariant_atr")
    images = table(text, "sprajt_wariant_obraz")
    colours = table(text, "sprajt_wariant_kolor")
    modes = table(text, "sprajt_wariant_tryb")
    lut = table(
        open(os.path.join(os.path.dirname(sys.argv[1]), "geometry.h"), encoding="utf-8").read(),
        "spr_lut",
    )
    bl = check_geometry(lut)
    if bl:
        print("vertical table: %d differences: %s" % (len(bl), bl[:5]))
        return 1

    seed = 12345

    def random_byte():
        nonlocal seed
        seed = (seed * 25173 + 13849) & 0xFFFF
        return seed >> 8

    missing = dropped = rotation = 0
    cache = [None] * N
    order = list(range(N))
    my = [0xFF] * N
    mx = [0] * N
    mo = [0] * N
    mk = [0] * N
    mmc = [0] * N
    ax = [0] * N
    d000 = [0, 0xFF] * 8
    colour = [0] * 8
    pointer = [0x80] * 8
    expected = []
    for k in range(FRAMES):
        for i in range(N):
            r = random_byte()
            if r & 7 == 0:
                x = 0xF8
                y = 0xF8
                code = random_byte()
                attr = random_byte()
            elif r & 7 == 1:
                x = random_byte()
                y = random_byte()
                code = 0
                attr = 0
            else:
                x = random_byte()
                code = random_byte()
                if r & 0x80:
                    code &= 0x3F
                attr = ATTRIBUTES[(r >> 3) & 7]
                if r & 0x78 == 0x78:
                    attr = random_byte()
                y = random_byte()
                if r & 0x40:
                    y = 16 + (y & 0x7F)
            if i == 0 and k < 256:
                x, code, attr, y = k, 0x21, 0x40, 100
            sy = 0xFF
            ax[i] = x
            if 0 < y <= 224:
                if cache[i] != (code, attr):
                    cache[i] = (code, attr)
                    kk = code & 0x3F
                    v0, v1 = start[kk], start[kk + 1]
                    if (code | attr) == 0 or v0 == v1:
                        mo[i] = 0
                    else:
                        v = next((q for q in range(v0, v1) if attributes[q] == attr & 0xCF), None)
                        if v is None:
                            missing = (missing + 1) & 0xFF
                            v = next(
                                (q for q in range(v0, v1) if attributes[q] & 0xC0 == attr & 0xC0),
                                v0,
                            )
                        mo[i] = (0x80 + images[v]) & 0xFF
                        mk[i] = colours[v]
                        mmc[i] = modes[v]
                if mo[i]:
                    sy = lut[x]
                    mx[i] = (y + 8) & 0xFF
            my[i] = sy
        if my[22] < 250:
            if my[23] < 250 and (ax[23] - ax[22]) & 0xFF == 16:
                my[23] = my[22] + 16 if my[22] + 16 < 250 else 0xFF
            if my[0] < 250 and (ax[0] - ax[22] + 16) & 0xFF < 48:
                my[0] = (my[22] + ax[0] - ax[22]) & 0xFF
        # Stable sort retains the order of tied slots across frames.
        order.sort(key=lambda s: my[s])
        ypos = [my[s] for s in order]

        # Each entry holds raster line, colour, X, Y, pointer and multicolour bit.
        plan = [
            [0, mk[order[u]], mx[order[u]], ypos[u], mo[order[u]], bool(mmc[order[u]])]
            for u in range(8)
        ]
        irq_line = 0
        for q in range(8, N):
            if ypos[q] >= 250:
                break
            s = order[q]
            e8 = len(plan) - 8
            if ypos[q] - plan[e8][3] < 21:
                first = min(range(e8, e8 + 8), key=lambda v: (plan[v][3], v))
                if plan[first][5] != plan[e8][5]:
                    first = e8
                w = plan[first][3] + 21
                drop = False
                if w > ypos[q]:
                    w += 3
                    drop = (
                        mx[s] == mx[22]
                        or w - ypos[q] > 8
                        or w >= 250
                        or any(ypos[i] < w and mx[order[i]] == mx[22] for i in range(q + 1, N))
                    )
                    if not drop:
                        ypos[q:] = [max(v, w) for v in ypos[q:]]
                if drop:
                    dropped = (dropped + 1) & 0xFF
                    rotation = (rotation * 5 + 1) & 0xFF
                    j = rotation >> 4
                    for _ in range(9):
                        if j > 8:
                            j -= 9
                        if j == 8:
                            if mx[s] != mx[22]:
                                break
                        elif plan[e8 + j][2] != mx[22]:
                            plan[e8 + j][1:] = [mk[s], mx[s], ypos[q], mo[s], bool(mmc[s])]
                            break
                        j += 1
                    continue
                if first != e8:
                    plan[first][1:], plan[e8][1:] = plan[e8][1:], plan[first][1:]
            available = plan[e8][3] + 17
            # Leave sixteen lines for the IRQ to update a group.
            if available > irq_line:
                irq_line = max(available, ypos[q] - 16)
            plan.append([irq_line, mk[s], mx[s], ypos[q], mo[s], bool(mmc[s])])
        mcm = sum(plan[u][5] << u for u in range(8))
        d01c = mcm
        for u in range(8):
            colour[u] = plan[u][1]
            pointer[u] = plan[u][4]
            d000[2 * u] = plan[u][2]
            d000[2 * u + 1] = plan[u][3]
        changes = []
        for i, (raster, c, x, y, o, t) in enumerate(plan[8:]):
            mcm = mcm & ~(1 << (i & 7)) & 0xFF | t << (i & 7)
            changes.append((raster, [c, x, y, o, mcm]))
        expected.append(
            "K %s %s %s %s %s0"
            % (
                h(d000),
                h([d01c]),
                h(colour),
                h(pointer),
                "".join("%02x:%s " % (line, h(d)) for line, d in changes),
            )
        )
    expected.append("MISSING %d DROPPED %d" % (missing, dropped))

    actual = [line for line in trace if line.startswith("K ") or line.startswith("MISSING ")]
    if len(actual) != FRAMES + 1:
        sys.exit("Incomplete Oscar64 trace")
    differences = 0
    for i in range(max(len(expected), len(actual))):
        a = expected[i] if i < len(expected) else "(missing)"
        b = actual[i] if i < len(actual) else "(missing)"
        if a.rstrip() != b.rstrip():
            differences += 1
            if differences <= 3 and not expect_change:
                print("difference on line %d:\n  model: %s\n  C64:   %s" % (i, a, b))
    if expect_change:
        if differences != 1 or expected[300].rstrip() == actual[300].rstrip():
            sys.exit("Expected a single mismatch in frame 300")
        print("Detected the one-pixel shift in frame 300")
        return 0
    print(
        "Sprite plans: %d frames, %d differences, %d fallback images"
        % (FRAMES, differences, missing)
    )
    return 1 if differences else 0


if __name__ == "__main__":
    sys.exit(main())

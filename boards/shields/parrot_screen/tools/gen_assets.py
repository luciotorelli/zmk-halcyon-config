"""Turn assets.json (from extract2.js) into parrot_assets.c/.h and font.inc.
Run: node extract2.js && python3 gen_assets.py  (needs `npm i @napi-rs/canvas`)."""
import json, re
d = json.load(open('assets.json'))
def crop(rows, white_is_ink=False):
    ink = '0' if white_is_ink else '1'
    pts = [(x, y) for y, r in enumerate(rows) for x, c in enumerate(r) if c == ink]
    x0 = min(p[0] for p in pts); x1 = max(p[0] for p in pts)
    y0 = min(p[1] for p in pts); y1 = max(p[1] for p in pts)
    return x0, y0, x1 - x0 + 1, y1 - y0 + 1, [r[x0:x1 + 1] for r in rows[y0:y1 + 1]], ink
out = ["/* Generated from option-F.html (badge) by gen_assets.py. 1 = ink pixel, MSB first. */",
       "#include <stdint.h>", "#include \"parrot_assets.h\"", ""]
hdr = ["#pragma once", "#include <stdint.h>", "struct pbm { int16_t x, y, w, h; const uint8_t *bits; };"]
for name, (rows, wi) in {"parrot_img": (d['pf'], True), "arcs_link_img": (d['arcs'][0], False),
                         "arcs_lost_img": (d['arcs'][1], False)}.items():
    x, y, w, h, cr, ink = crop(rows, wi)
    bpr = (w + 7) // 8; data = []
    for r in cr:
        for b in range(bpr):
            v = 0
            for k in range(8):
                i = b * 8 + k
                v = (v << 1) | (1 if i < w and r[i] == ink else 0)
            data.append(v)
    out.append(f"static const uint8_t {name}_bits[] = {{")
    for i in range(0, len(data), 16):
        out.append("    " + ", ".join(f"0x{v:02x}" for v in data[i:i + 16]) + ",")
    out.append("};")
    out.append(f"const struct pbm {name} = {{{x}, {y}, {w}, {h}, {name}_bits}};\n")
    hdr.append(f"extern const struct pbm {name};")
open('../parrot_assets.c', 'w').write("\n".join(out))
open('../parrot_assets.h', 'w').write("\n".join(hdr) + "\n")
src = open('design.js').read()
F = json.loads(re.search(r'const F=(\{.*?\});', src).group(1))
lines = []
for ch, b in F.items():
    rows = [int(b[r * 5:r * 5 + 5], 2) for r in range(7)]
    lines.append(f"    {{'{ch}', {{{', '.join('0x%02x' % v for v in rows)}}}}},")
open('../font.inc', 'w').write("\n".join(lines) + "\n")

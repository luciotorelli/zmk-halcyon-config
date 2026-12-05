"""PGMs from host_test -> 4x nearest-neighbour PNGs + a contact sheet (4x, then 1x, then a
0.5x 'from across the room' row). Needs Pillow."""
import sys, os
from PIL import Image
d = sys.argv[1]
names = ["layer1-pc-82", "layer2-battery-41", "layer3-charge-100", "layer4-pc-lost-12"]
extra = ["bat-5", "bat-100-pc", "bat-0-charge", "bat-41-pc"]
ims = {}
for n in names + extra:
    im = Image.open(os.path.join(d, n + ".pgm")).convert("L")
    ims[n] = im
    im.resize((im.width * 4, im.height * 4), Image.NEAREST).save(os.path.join(d, n + ".png"))
W, H, g = 88, 184, 4
big = [ims[n].resize((W * 4, H * 4), Image.NEAREST) for n in names]
small = [ims[n].resize((W // 2, H // 2), Image.BOX) for n in names]
sheet = Image.new("L", (g + 4 * (W * 4 + g), g + H * 4 + g + H + g + H // 2 + g), 160)
for i, b in enumerate(big):
    sheet.paste(b, (g + i * (W * 4 + g), g))
for i, n in enumerate(names):
    sheet.paste(ims[n], (g + i * (W + g), g + H * 4 + g))
for i, s in enumerate(small):
    sheet.paste(s, (g + i * (W // 2 + g), g + H * 4 + g + H + g))
sheet.save(os.path.join(d, "all-four.png"))

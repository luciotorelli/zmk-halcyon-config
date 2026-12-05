"""PGMs from host_test -> 4x nearest-neighbour PNGs + a contact sheet. Needs Pillow."""
import sys, os
from PIL import Image
d = sys.argv[1]
names = ["layer1-usb-82", "layer2-battery-41", "layer3-battery-100", "layer4-usb-lost-12"]
extra = ["bat-5", "bat-100-usb", "bat-0-usb"]
ims = {}
for n in names + extra:
    im = Image.open(os.path.join(d, n + ".pgm")).convert("L")
    ims[n] = im
    im.resize((im.width * 4, im.height * 4), Image.NEAREST).save(os.path.join(d, n + ".png"))
W, H, g = 88, 184, 4
big = [ims[n].resize((W * 4, H * 4), Image.NEAREST) for n in names]
sheet = Image.new("L", (g + 4 * (W * 4 + g), g + H * 4 + g + H + g), 160)
for i, b in enumerate(big):
    sheet.paste(b, (g + i * (W * 4 + g), g))
for i, n in enumerate(names):
    sheet.paste(ims[n], (g + i * (W + g), g + H * 4 + g))
sheet.save(os.path.join(d, "all-four.png"))

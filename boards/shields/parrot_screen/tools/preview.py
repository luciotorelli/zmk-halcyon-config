"""PGMs from host_test -> 4x nearest-neighbour PNGs + a contact sheet (4x, then 1x). Needs Pillow."""
import sys, os, glob
from PIL import Image
d = sys.argv[1]
names = ["dongle-pc-82-64", "bt1-battery-41-100", "bt2-away-charge-100-7", "lost-12",
         "cable-90-right-unknown", "bt5-5-0"]
W, H, g = 88, 184, 6
ims = [Image.open(os.path.join(d, n + ".pgm")).convert("L") for n in names]
for n, im in zip(names, ims):
    im.resize((W * 4, H * 4), Image.NEAREST).save(os.path.join(d, n + ".png"))
cols = len(names)
sheet = Image.new("L", (g + cols * (W * 3 + g), g + H * 3 + g + H + g), 160)
for i, im in enumerate(ims):
    sheet.paste(im.resize((W * 3, H * 3), Image.NEAREST), (g + i * (W * 3 + g), g))
    sheet.paste(im, (g + i * (W * 3 + g), g + H * 3 + g))
sheet.save(os.path.join(d, "all-states.png"))

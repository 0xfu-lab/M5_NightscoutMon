"""Draw the display calls of the host tests (scene_*.log) as PNG files and one contact sheet.

    python3 render_preview.py build        # needs Pillow

The fonts are an approximation of the built-in free fonts, so widths differ a little from the real display.
"""

import glob
import os
import sys

from PIL import Image, ImageDraw, ImageFont

SCALE = 2
BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
REGULAR = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
_fonts = {}


def rgb565(c):
    c = int(c)
    return (((c >> 11) & 31) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31)


def font(pt, bold, size):
    px = max(6, int(pt * 2.02 * size * 0.8 * SCALE))     # DejaVu digits are wider than FreeSans: scale down
    key = (px, bold)
    if key not in _fonts:
        try:
            _fonts[key] = ImageFont.truetype(BOLD if bold else REGULAR, px)
        except OSError:                                    # no DejaVu on this machine: the font built into Pillow
            _fonts[key] = ImageFont.load_default(px)
    return _fonts[key]


ANCHORS = {0: "la", 1: "ma", 2: "ra", 3: "lm", 4: "mm", 5: "rm", 6: "ls", 7: "ms", 8: "rs"}


def render(log, out):
    image = Image.new("RGB", (320 * SCALE, 240 * SCALE), (0, 0, 0))
    d = ImageDraw.Draw(image)
    for line in open(log):
        line = line.rstrip("\n")
        if line.startswith("str "):
            head, text = line.split("|", 1)
            x, y, datum, pt, bold, size, fg, bg = map(int, head.split()[1:])
            anchor = ANCHORS[datum]
            if datum in (6, 7, 8):
                anchor = anchor[0] + "d"                   # the bottom of a text, not its baseline
            f = font(pt, bold, size)
            if bg != 0:
                d.rectangle(d.textbbox((x * SCALE, y * SCALE), text, font=f, anchor=anchor), fill=rgb565(bg))
            d.text((x * SCALE, y * SCALE), text, font=f, fill=rgb565(fg), anchor=anchor)
            continue
        kind, *a = line.split()
        a = list(map(int, a))
        if kind == "frect":
            d.rectangle([a[0] * SCALE, a[1] * SCALE, (a[0] + a[2]) * SCALE - 1, (a[1] + a[3]) * SCALE - 1], fill=rgb565(a[4]))
        elif kind == "rect":
            d.rectangle([a[0] * SCALE, a[1] * SCALE, (a[0] + a[2]) * SCALE - 1, (a[1] + a[3]) * SCALE - 1], outline=rgb565(a[4]))
        elif kind == "rrect":
            d.rounded_rectangle([a[0] * SCALE, a[1] * SCALE, (a[0] + a[2]) * SCALE - 1, (a[1] + a[3]) * SCALE - 1], radius=3 * SCALE, outline=rgb565(a[4]))
        elif kind == "line":
            d.line([a[0] * SCALE, a[1] * SCALE, a[2] * SCALE, a[3] * SCALE], fill=rgb565(a[4]), width=SCALE)
        elif kind == "tri":
            d.polygon([(a[0] * SCALE, a[1] * SCALE), (a[2] * SCALE, a[3] * SCALE), (a[4] * SCALE, a[5] * SCALE)], fill=rgb565(a[6]))
        elif kind == "circle":
            d.ellipse([(a[0] - a[2]) * SCALE, (a[1] - a[2]) * SCALE, (a[0] + a[2]) * SCALE, (a[1] + a[2]) * SCALE], outline=rgb565(a[3]), width=SCALE)
        elif kind == "fcircle":
            d.ellipse([(a[0] - a[2]) * SCALE, (a[1] - a[2]) * SCALE, (a[0] + a[2]) * SCALE, (a[1] + a[2]) * SCALE], fill=rgb565(a[3]))
    d.line([0, 220 * SCALE, 320 * SCALE, 220 * SCALE], fill=(60, 60, 60), width=1)    # the info line of the firmware starts here
    image.save(out)


def main(directory):
    logs = sorted(glob.glob(os.path.join(directory, "scene_*.log")))
    if not logs:
        sys.exit("no scene_*.log in %s, run the reader_ui test first" % directory)
    images = []
    for log in logs:
        png = log[:-4] + ".png"
        render(log, png)
        images.append(Image.open(png))
    w, h = images[0].size
    rows = (len(images) + 1) // 2
    sheet = Image.new("RGB", (2 * (w + 10), rows * (h + 10)), (40, 40, 40))
    for i, im in enumerate(images):
        sheet.paste(im, ((i % 2) * (w + 10), (i // 2) * (h + 10)))
    sheet.save(os.path.join(directory, "preview_sheet.png"))
    print("rendered %d scenes: %s" % (len(images), ", ".join(os.path.basename(p)[6:-4] for p in logs)))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "build")

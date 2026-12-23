"""Make the disc label images in artwork/cover/ (800x800):
input-tester-disc.png (under the blank Xbox disc overlay) and
input-tester-disc-no-overlay.png (just the printed label, rim to hub).

  python artwork/make_disc.py <background.png> <disc overlay.png> <XBOX Original Bold .ttf>

The source images go in artwork/source/ (see CREDITS.md there). The background,
the overlay and the font are not in git.
"""
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
if len(sys.argv) != 4:
    sys.exit(__doc__)
BG, OVL, FONT = sys.argv[1:4]
HERE = os.path.dirname(os.path.abspath(__file__))
A, OUT = os.path.join(HERE, "source"), os.path.join(HERE, "cover")
S, C, R_LABEL, R_HUB = 800, 400, 372, 114
GREEN = (120, 200, 60)
def load(p):
    im = Image.open(os.path.join(A, p)).convert("RGBA")
    im.putalpha(im.getchannel("A").point(lambda v: 0 if v < 16 else v))
    return im.crop(im.getbbox())
pad = load("gamepad_nelphine.png")
kbd = load("keyboard_hiclipart.png")
mse = load("mouse_muhammad_abdullah.png")

# background: the green grid, scaled to cover the disc, centred
bg = Image.open(BG).convert("RGBA")
k = S / bg.width
bg = bg.resize((S, round(bg.height * k)), Image.LANCZOS)
top = (bg.height - S) // 2
art = bg.crop((0, top, S, top + S))

def place(src, w, h, cx, cy):
    s = min(w / src.width, h / src.height)
    a = src.resize((round(src.width * s), round(src.height * s)), Image.LANCZOS)
    art.alpha_composite(a, (round(cx - a.width / 2), round(cy - a.height / 2)))
place(pad, 236, 172, 168, 386)     # left of the hub
place(kbd, 236, 96, 634, 372)      # right of the hub
place(mse, 64, 86, 400, 566)       # under the hub

# title along the bottom, same style as the covers
d = ImageDraw.Draw(art)
text, size = "Input Tester", 90
while ImageFont.truetype(FONT, size).getlength(text) > 440: size -= 1
font = ImageFont.truetype(FONT, size)
w = d.textlength(text, font=font); x = (S - w) / 2; y = 640 - font.getbbox(text)[1]
glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
ImageDraw.Draw(glow).text((x, y), text, font=font, fill=GREEN + (200,), stroke_width=5, stroke_fill=GREEN + (200,))
art.alpha_composite(glow.filter(ImageFilter.GaussianBlur(8)))
d.text((x, y), text, font=font, fill=(255, 255, 255), stroke_width=3, stroke_fill=(16, 70, 16))

def ring(r_out, r_in):
    m = Image.new("L", (S * 4, S * 4), 0); md = ImageDraw.Draw(m)
    md.ellipse([(C - r_out) * 4, (C - r_out) * 4, (C + r_out) * 4, (C + r_out) * 4], fill=255)
    if r_in: md.ellipse([(C - r_in) * 4, (C - r_in) * 4, (C + r_in) * 4, (C + r_in) * 4], fill=0)
    return m.resize((S, S), Image.LANCZOS)

# with the overlay: art fills the label, the overlay goes on top
witho = art.copy(); witho.putalpha(ring(R_LABEL + 2, R_HUB - 4))
ovl = Image.open(OVL).convert("RGBA")
witho.alpha_composite(ovl)
witho.save(os.path.join(OUT, "input-tester-disc.png"))
# without the overlay: just the printed label (rim to hub), transparent elsewhere
bare = art.copy(); bare.putalpha(ring(R_LABEL, R_HUB))
bare.save(os.path.join(OUT, "input-tester-disc-no-overlay.png"))
print("wrote input-tester-disc, input-tester-disc-no-overlay")

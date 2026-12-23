"""Make artwork/cover/input-tester-back.png, the rear cover (762x1080): the
launcher and the three testers, with a short description of each.

  python artwork/make_back_cover.py <XBOX Original Bold .ttf>

The screenshots are xemu captures in artwork/cover/screens/ (16:9, as xemu
stretches the Xbox's 640x480 picture); they are squeezed back to 4:3 here.
The font is not in git.
"""
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
if len(sys.argv) != 2:
    sys.exit(__doc__)
FONT = sys.argv[1]
HERE = os.path.dirname(os.path.abspath(__file__))
SCREENS, OUT = os.path.join(HERE, "cover", "screens"), os.path.join(HERE, "cover")
W, H = 762, 1080
GREEN, WHITE, BODY, DIM = (120, 200, 60), (255, 255, 255), (222, 226, 232), (150, 156, 168)
F = lambda n, s: ImageFont.truetype("C:/Windows/Fonts/" + n, s)
im = Image.new("RGB", (W, H), (20, 22, 32))
d = ImageDraw.Draw(im)
# subtle top-to-bottom shade, like the reference
for y in range(H):
    v = int(26 - 10 * y / H)
    d.line([(0, y), (W, y)], fill=(v, v + 2, v + 12))

# ---- title, same style as the front ----
def glow_text(text, font, y):
    w = d.textlength(text, font=font); x = (W - w) / 2; y -= font.getbbox(text)[1]
    g = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(g).text((x, y), text, font=font, fill=GREEN + (200,), stroke_width=6, stroke_fill=GREEN + (200,))
    base = im.convert("RGBA"); base.alpha_composite(g.filter(ImageFilter.GaussianBlur(10)))
    ImageDraw.Draw(base).text((x, y), text, font=font, fill=WHITE, stroke_width=4, stroke_fill=(16, 70, 16))
    return base.convert("RGB")
size = 120
while ImageFont.truetype(FONT, size).getlength("Input Tester") > W - 90: size -= 2
im = glow_text("Input Tester", ImageFont.truetype(FONT, size), 52)
d = ImageDraw.Draw(im)
sub = "Three input testers and a launcher on one disc"
d.text(((W - d.textlength(sub, font=F("segoeui.ttf", 19))) / 2, 128), sub, font=F("segoeui.ttf", 19), fill=WHITE)

# ---- screenshots, 2 x 2, each with a heading and a short blurb ----
def shot(name):
    s = Image.open(os.path.join(SCREENS, name)).convert("RGB")
    return s.resize((304, 228), Image.LANCZOS)          # back to the Xbox's 640x480 (4:3)
items = [
    (shot("launcher.png"), "The launcher",
     "Pick a tester with a gamepad, a keyboard or a mouse. Each card shows whether its device is plugged in."),
    (shot("gamepad.png"), "Gamepad",
     "Every button, stick and trigger on any controller port, with rumble and dead-zone checks."),
    (shot("keyboard.png"), "Keyboard",
     "A typing console for USB keyboards, with help, clear, reboot and exit commands."),
    (shot("mouse.png"), "Mouse",
     "Move, click and scroll a USB mouse to spin, slide and zoom a model plane."),
]
H1, P = F("segoeui.ttf", 23), F("segoeui.ttf", 16)
def wrap(text, font, width):
    lines, cur = [], ""
    for w in text.split():
        t = (cur + " " + w).strip()
        if d.textlength(t, font=font) <= width: cur = t
        else: lines.append(cur); cur = w
    return lines + [cur]
SW, SH = 320, 244                      # frame size: 304x228 picture + 8 px border
GAP = 34; X0 = (W - 2 * SW - GAP) // 2; TOP, ROW = 180, 382
for i, (s, head, blurb) in enumerate(items):
    x = X0 + (i % 2) * (SW + GAP); y = TOP + (i // 2) * ROW
    d.rectangle((x, y, x + SW - 1, y + SH - 1), fill=GREEN)
    im.paste(s, (x + 8, y + 8))
    d.text((x, y + SH + 10), head, font=H1, fill=GREEN)
    for j, line in enumerate(wrap(blurb, P, SW)):
        d.text((x, y + SH + 44 + j * 21), line, font=P, fill=BODY)

# ---- how-to line ----
how = ["Hold LT + RT + BACK in any tester to go back to the launcher.",
       "Keyboards and mice plug in through a USB adapter on a controller port."]
for j, line in enumerate(how):
    f = F("segoeui.ttf", 17)
    d.text(((W - d.textlength(line, font=f)) / 2, 950 + j * 24), line, font=f, fill=WHITE)

# ---- footer band ----
d.rectangle((0, 1012 - 0, W, H), fill=(6, 6, 8))
foot = ["Built with RXDK by ChrisGPlugs. Testers from the RXDK-Samples input samples (GPL-3.0).",
        "Art: gamepad by Nelphine, keyboard from HiClipart, mouse by muhammad.abdullah.",
        "Homebrew. Not for sale."]
for j, line in enumerate(foot):
    d.text((X0, 1020 + j * 19), line, font=F("segoeui.ttf", 13), fill=DIM)
tid = "Title ID 494E5054"
d.text((W - X0 - d.textlength(tid, font=F("segoeui.ttf", 13)), 1020 + 2 * 19), tid, font=F("segoeui.ttf", 13), fill=DIM)
im.save(os.path.join(OUT, "input-tester-back.png"))
print("wrote input-tester-back")

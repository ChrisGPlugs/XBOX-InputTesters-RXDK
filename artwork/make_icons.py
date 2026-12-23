"""Draw the launcher's three menu icons (gamepad, keyboard, mouse).

Writes 128x128 RGBA TGAs (plus PNG previews) next to this script. Each icon is
drawn at 4x and scaled down for smooth edges. Run: python artwork/make_icons.py
"""
import os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
S = 4                      # supersample factor
N = 128 * S                # canvas size while drawing

BODY = (226, 230, 238, 255)
EDGE = (40, 44, 56, 255)
DARK = (58, 62, 76, 255)
KEY = (250, 251, 253, 255)
SHADE = (190, 196, 208, 255)


def px(v):
    return int(round(v * S))


def rr(d, box, r, fill, outline=None, width=0):
    d.rounded_rectangle([px(c) for c in box], radius=px(r), fill=fill,
                        outline=outline, width=px(width) if width else 0)


def ellipse(d, box, fill, outline=None, width=0):
    d.ellipse([px(c) for c in box], fill=fill, outline=outline,
              width=px(width) if width else 0)


def gamepad():
    im = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # Grips, then body on top
    ellipse(d, (6, 40, 54, 116), BODY, EDGE, 3)
    ellipse(d, (74, 40, 122, 116), BODY, EDGE, 3)
    rr(d, (14, 30, 114, 84), 26, BODY, EDGE, 3)
    # Cover the grip outlines where they meet the body
    rr(d, (17, 33, 111, 81), 23, BODY)
    ellipse(d, (9, 43, 51, 113), BODY)
    ellipse(d, (77, 43, 119, 113), BODY)
    rr(d, (20, 40, 108, 78), 18, BODY)
    # Left stick
    ellipse(d, (22, 40, 46, 64), SHADE, EDGE, 2)
    ellipse(d, (27, 45, 41, 59), DARK)
    # D-pad
    rr(d, (40, 66, 64, 76), 2, DARK)
    rr(d, (47, 59, 57, 83), 2, DARK)
    # Right stick
    ellipse(d, (66, 62, 88, 84), SHADE, EDGE, 2)
    ellipse(d, (70, 66, 84, 80), DARK)
    # Face buttons: Y top, X left, B right, A bottom
    for (cx, cy, col) in ((96, 38, (240, 196, 40, 255)),
                          (86, 48, (60, 120, 230, 255)),
                          (106, 48, (220, 60, 60, 255)),
                          (96, 58, (70, 180, 80, 255))):
        ellipse(d, (cx - 6, cy - 6, cx + 6, cy + 6), col, EDGE, 1.5)
    # Back / Start
    ellipse(d, (55, 42, 63, 50), DARK)
    ellipse(d, (65, 42, 73, 50), DARK)
    return im


def keyboard():
    im = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    rr(d, (4, 30, 124, 100), 8, BODY, EDGE, 3)
    x0, y0, k, g = 12, 37, 8.6, 1.4     # first key, key size, gap
    for row in range(4):
        x = x0 + (row * 3 if row else 0)
        cols = 11 - (1 if row else 0) - (row // 2)
        for c in range(cols):
            rr(d, (x, y0 + row * (k + g), x + k, y0 + row * (k + g) + k), 1.5,
               KEY, SHADE, 1)
            x += k + g
    # Space bar row
    yb = y0 + 4 * (k + g)
    rr(d, (12, yb, 29, yb + k), 1.5, KEY, SHADE, 1)
    rr(d, (32, yb, 92, yb + k), 1.5, KEY, SHADE, 1)
    rr(d, (95, yb, 116, yb + k), 1.5, KEY, SHADE, 1)
    # Status lights
    for i, col in enumerate(((70, 180, 80, 255), (70, 180, 80, 255), (90, 96, 110, 255))):
        ellipse(d, (100 + i * 7, 32, 104 + i * 7, 36), col)
    return im


def mouse():
    im = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # Cord
    d.line([(px(64), px(26)), (px(64), px(14)), (px(76), px(6)), (px(92), px(4))],
           fill=EDGE, width=px(3), joint="curve")
    # Body
    ellipse(d, (30, 22, 98, 124), BODY, EDGE, 3)
    # Button split and wheel
    d.line([(px(31), px(62)), (px(97), px(62))], fill=EDGE, width=px(2.5))
    d.line([(px(64), px(24)), (px(64), px(62))], fill=EDGE, width=px(2.5))
    rr(d, (59, 32, 69, 52), 5, DARK)
    for y in (37, 42, 47):
        d.line([(px(61), px(y)), (px(67), px(y))], fill=SHADE, width=px(1))
    # Side button hint
    rr(d, (29, 68, 34, 84), 2, SHADE)
    return im


def from_art(filename):
    """Fit a trimmed source image into the 128x128 canvas with a small margin,
    centred. The sources are third-party art kept only locally in
    artwork/source/ (not in git; see CREDITS.md there). Returns None when the
    file is missing, so the committed icon is kept."""
    path = os.path.join(HERE, "source", filename)
    if not os.path.exists(path):
        return None
    src = Image.open(path).convert("RGBA")
    # Drop faint shadow/haze (alpha < 16), then trim the empty margins
    src.putalpha(src.getchannel("A").point(lambda v: 0 if v < 16 else v))
    src = src.crop(src.getbbox())
    box = N - 2 * px(4)
    scale = min(box / src.width, box / src.height)
    art = src.resize((round(src.width * scale), round(src.height * scale)), Image.LANCZOS)
    im = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    im.alpha_composite(art, ((N - art.width) // 2, (N - art.height) // 2))
    return im


def save(im, name):
    if im is None:
        print("kept", name, "(source image not present)")
        return
    small = im.resize((128, 128), Image.LANCZOS)
    small.save(os.path.join(HERE, name + ".png"))
    small.save(os.path.join(HERE, name + ".tga"))   # 32-bit with alpha
    print("wrote", name)


def load_art(filename):
    """A trimmed source image from artwork/source/, or None when it is missing."""
    path = os.path.join(HERE, "source", filename)
    if not os.path.exists(path):
        return None
    src = Image.open(path).convert("RGBA")
    src.putalpha(src.getchannel("A").point(lambda v: 0 if v < 16 else v))
    return src.crop(src.getbbox())


def title_source():
    """256x256 source for TITLEIMAGE.XBX / SAVEIMAGE.XBX (tools/make-titleimage.ps1):
    the three source images on black inside an Xbox-green frame. Keeps the
    committed picture when the source images are not present."""
    art = [load_art(n) for n in ("gamepad_nelphine.png", "keyboard_hiclipart.png",
                                 "mouse_muhammad_abdullah.png")]
    if None in art:
        print("kept titleimage-source (source images not present)")
        return
    pad, kbd, mse = art
    im = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    ImageDraw.Draw(im).rounded_rectangle([4, 4, 251, 251], radius=36, fill=(0, 0, 0, 255),
                                         outline=(120, 200, 60, 255), width=6)

    def place(src, w, h, cx, cy):
        s = min(w / src.width, h / src.height)
        a = src.resize((round(src.width * s), round(src.height * s)), Image.LANCZOS)
        im.alpha_composite(a, (round(cx - a.width / 2), round(cy - a.height / 2)))

    place(pad, 212, 138, 128, 84)
    place(kbd, 136, 82, 90, 192)
    place(mse, 62, 86, 198, 186)
    im.save(os.path.join(HERE, "titleimage-source.png"))
    print("wrote titleimage-source")


if __name__ == "__main__":
    save(from_art("gamepad_nelphine.png"), "icon_gamepad")
    save(from_art("keyboard_hiclipart.png"), "icon_keyboard")
    save(from_art("mouse_muhammad_abdullah.png"), "icon_mouse")
    # Combined preview on the launcher's background colour
    prev = Image.new("RGBA", (3 * 128 + 4 * 16, 160), (0, 40, 120, 255))
    for i, n in enumerate(("icon_gamepad", "icon_keyboard", "icon_mouse")):
        ic = Image.open(os.path.join(HERE, n + ".png"))
        prev.alpha_composite(ic, (16 + i * 144, 16))
    prev.save(os.path.join(HERE, "preview.png"))
    title_source()

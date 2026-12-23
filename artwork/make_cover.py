"""Make the cover images in artwork/cover/: the gamepad, keyboard and mouse
artwork (the same arrangement as the title image), with and without an
"Input Tester" title, on the green background and transparent.

  python artwork/make_cover.py <background.png> <XBOX Original Bold .ttf>

The source images go in artwork/source/ (see CREDITS.md there). The background
image and the font are not in git; the images are as big as the background.
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "cover")


def load(name):
    im = Image.open(os.path.join(HERE, "source", name)).convert("RGBA")
    im.putalpha(im.getchannel("A").point(lambda v: 0 if v < 16 else v))
    return im.crop(im.getbbox())


def main(bg_path, font_path):
    pad = load("gamepad_nelphine.png")
    kbd = load("keyboard_hiclipart.png")
    mse = load("mouse_muhammad_abdullah.png")
    bg = Image.open(bg_path).convert("RGBA")
    W, H = bg.size

    def art(scale, top):
        """The title image's arrangement (a 256-unit box), scaled; top = the group's top."""
        layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        ox, oy = W / 2 - 128 * scale, top - 15 * scale
        for src, w, h, cx, cy in ((pad, 212, 138, 128, 84), (kbd, 136, 82, 90, 192),
                                  (mse, 62, 86, 198, 186)):
            s = min(w * scale / src.width, h * scale / src.height)
            a = src.resize((round(src.width * s), round(src.height * s)), Image.LANCZOS)
            layer.alpha_composite(a, (round(ox + cx * scale - a.width / 2),
                                      round(oy + cy * scale - a.height / 2)))
        return layer

    def title(y):
        layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        d = ImageDraw.Draw(layer)
        text, size = "Input Tester", 120
        while True:   # the largest size that fits with a margin
            font = ImageFont.truetype(font_path, size)
            w = d.textlength(text, font=font)
            if w <= W - 90 or size <= 40:
                break
            size -= 2
        x, y = (W - w) / 2, y - font.getbbox(text)[1]
        glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        ImageDraw.Draw(glow).text((x, y), text, font=font, fill=(120, 230, 60, 200),
                                  stroke_width=6, stroke_fill=(120, 230, 60, 200))
        layer.alpha_composite(glow.filter(ImageFilter.GaussianBlur(10)))
        d.text((x, y), text, font=font, fill=(255, 255, 255, 255),
               stroke_width=4, stroke_fill=(16, 70, 16, 255))
        return layer

    plain = art(3.1, (H - 218 * 3.1) / 2)
    titled = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    titled.alpha_composite(title(70))
    titled.alpha_composite(art(3.0, 232))

    os.makedirs(OUT, exist_ok=True)
    for name, layer in (("input-tester-art", plain), ("input-tester-art-title", titled)):
        layer.save(os.path.join(OUT, name + "-transparent.png"))
        out = bg.copy()
        out.alpha_composite(layer)
        out.convert("RGB").save(os.path.join(OUT, name + "-bg.png"))
        print("wrote", name)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])

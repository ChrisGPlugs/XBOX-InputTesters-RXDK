# Artwork credits

Only the finished 128x128 icons (`artwork/icon_*.png` / `.tga`) are in this
repo; the source images below are not. To rebuild the icons, download each
image from its link, save it in this folder under the heading's file name,
and run `python artwork/make_icons.py`. The script trims faint shadows and
empty margins itself.

## gamepad_nelphine.png

"Classic Xbox controller S in Vector" by **Nelphine**, published 29 Aug 2013.
https://www.deviantart.com/nelphine/art/Classic-Xbox-controller-S-in-Vector-396759622

Used for the launcher's Gamepad icon (`artwork/icon_gamepad.*`, scaled down by
`artwork/make_icons.py`). The artist asks: "If you use my artwork please
credit me!" © 2013–2026 Nelphine. No other licence is stated.

## keyboard_hiclipart.png

Keyboard clipart from HiClipart:
https://www.hiclipart.com/free-transparent-background-png-clipart-ykpvx

HiClipart states that its images are for non-commercial use, with no
attribution required; credited here anyway. The original author is not named
on the page. Used for the Keyboard icon.

## mouse_muhammad_abdullah.png

"Dark grey wireless computer mouse with scroll wheel" by **muhammad.abdullah**
on Magnific:
https://www.magnific.com/free-psd/dark-grey-wireless-computer-mouse-with-scroll-wheel_426595315.htm

Free licence, attribution required. Used for the Mouse icon (the PNG from the
download; any size works).

## Cover images (`artwork/cover/`)

Front covers: made by `artwork/make_cover.py` from the three images above, plus:

- a green grid background image supplied by the project owner (pass its
  path to the script). `artwork/OGX_BG.png` (1024x576) is that background
  for use in a dashboard; the committed covers and disc labels were made from
  a 762x974 portrait
  version that is not, so remaking them from `OGX_BG.png` frames the grid a
  little differently;
- the title font, XBOX Original Bold, (c) Lyric West 2020, all rights
  reserved. The font file is not in git; only the rendered text is in the
  images.

Rear cover (`input-tester-back.png`): made by `artwork/make_back_cover.py` from
our own xemu screenshots of the launcher and testers (`cover/screens/`) and
the same font. Its footer repeats the art credits above.

Disc labels (`input-tester-disc.png`, `input-tester-disc-no-overlay.png`):
made by `artwork/make_disc.py` from the three images above, the same
background and font, and a blank Xbox disc overlay supplied by the project
owner (not in git). The overlay, seen in `input-tester-disc.png`, carries the
Xbox logo, a Microsoft trademark; this is an unofficial homebrew disc.

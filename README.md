# Input Testers (RXDK)

A launcher for three original Xbox input testers, built with RXDK:

![The launcher: Gamepad, Keyboard and Mouse cards](docs/launcher.png)

| Tester   | From RXDK-Samples          | Tests                                         |
|----------|----------------------------|-----------------------------------------------|
| Gamepad  | `Input/Gamepad`            | buttons, sticks, triggers, rumble, dead zones |
| Keyboard | `Input/DebugKeyboard`      | USB keyboard (console with typed commands)    |
| Mouse    | `Input/DebugMouse`         | USB mouse movement, buttons, wheel            |

Title ID: `0x494E5054` ("INPT"), shared by the launcher and the three testers.

## Using it

The launcher shows a card for each tester, with a picture, a name and whether
that device is connected. Any of the three devices can drive it:

- **Gamepad:** D-pad or left stick to choose, **A** or **START** to start.
- **Keyboard:** arrow keys or Tab to choose, **Enter** or Space to start.
  **1**, **2**, **3** (or **G**, **K**, **M**) start a tester directly.
- **Mouse:** point at a card and click the left button.

To get back to the launcher from a tester:

- any tester: hold **LT + RT + BACK** on a pad for one second
- Keyboard tester: type `exit` in its console (Esc opens the console)
- Mouse tester: press the left, right and wheel buttons together

### Other USB controllers (from v1.1.0)

From v1.1.0 the testers are built on an RXDK whose driver also reads some
non-Xbox USB pads (driver work by **HoRnEyDvL**) and hands them to titles as
an ordinary Xbox controller, so they show up in the **Gamepad** tester:

- PlayStation DualShock 4 and DualSense
- Nintendo Switch Pro Controller and Joy-Con charging grip (one pad)
- Xbox One / Series and wired Xbox 360 controllers
- Steam Controller and Winbrook pads

Plug them in through a USB adapter in a controller port. We have not tested
these ourselves yet: reports (which pad, which adapter, what works) are
welcome. The console's own in-game reset combo works with them too.

The samples framework's own **LT + RT + BLACK** still goes to the dashboard.

Video: the testers draw a fixed 640x480 screen and have no 480p/720p/1080i
code, so the launcher uses the same 640x480 mode.

Keyboards and mice need a USB adapter on a controller port.

### If a mouse does not work

The Mouse tester shows what the driver found under its title: a coloured line
(whether older XDK-built apps can read this mouse too) and two small grey lines
(how the driver reads the mouse, a running wheel total and the buttons held).
If a mouse does not move, scroll or click, turn the wheel a few notches, then
open an issue with a photo of that screen and the mouse's make and model.

The first grey line reads, for example,
`own format  flags 5A  get 0  desc 79/0000  X 8/16  W 40/8  rep 8  pkt 8`:

- `own format` or `boot`: whether the mouse is read in its own report format
  (mice with a wheel) or switched to the boot format (buttons, X, Y)
- `desc`: bytes of the mouse's HID report descriptor read / USB status
  (`0000` = read OK)
- `get`: bytes the mouse answered GET_REPORT with (0: it refused, which is common)
- `X`, `W`: where X and the wheel are in its report (bit offset / size in bits)
- `rep`, `pkt`: its report size and USB packet size, in bytes

## Disc layout

```
default.xbe              launcher           Media\  fonts + icons
Gamepad\default.xbe      gamepad tester     Gamepad\Media\
Keyboard\default.xbe     keyboard tester    Keyboard\Media\
Mouse\default.xbe        mouse tester       Mouse\Media\
```

`XLaunchNewImage` keeps the `D:` mapping, so a tester started by the launcher
still sees the launcher's folder as `D:\`. Each tester checks for
`D:\<folder>\default.xbe` at startup and, if it's there, loads its media from
`D:\<folder>\Media\` and returns to `D:\default.xbe`
(`testers/common/launcher_link.h`). Run on its own, a tester uses `D:\Media\`
and goes to the dashboard instead.

## Building

```
pwsh -File tools/build-all.ps1            # testers, then launcher + ISO
pwsh -File tools/build-all.ps1 -Clean     # from scratch
```

Outputs:

- `out/Release/XISO/InputTesters.iso` for xemu
- `out/dist/` to copy to the Xbox (FTP the whole folder)

`tools/build-all.ps1` builds each tester in `testers/`, stages it into
`Gamepad/`, `Keyboard/` and `Mouse/` (git-ignored), and then builds the
launcher, whose `deployPaths` put those folders on the disc. The testers use
the shared samples code in `../../RXDK-Samples/RxdkSamples/Common`.

Icons and the title image are made by `artwork/make_icons.py`. The three menu
icons are scaled from third-party images (see Credits). Only the finished
128x128 icons are in git. To rebuild them, download the images from the
links in `artwork/source/CREDITS.md` into `artwork/source/` under the names
given there; without them the script keeps the committed icons. The title
image (the same three images on black in a green frame) is made from those
source images too, and kept as `artwork/titleimage-source.png`.

`artwork/cover/` has cover images (762x974) of the same artwork, with and
without an "Input Tester" title, on a green background and transparent. They
are made by `artwork/make_cover.py` from the source images, a background image
and the XBOX Original Bold font (neither of those is in git). The rear cover,
`artwork/cover/input-tester-back.png` (762x1080), is made by
`artwork/make_back_cover.py` from the xemu screenshots in
`artwork/cover/screens/` and the same font. Those screenshots are 16:9, as xemu
stretches the Xbox's 640x480 picture to fill its window;
`artwork/cover/screens/4x3/` has the same four at 640x480 (4:3). The disc labels (800x800),
`input-tester-disc.png` (under a blank Xbox disc overlay) and
`input-tester-disc-no-overlay.png` (the printed ring only), are made by
`artwork/make_disc.py` from the source images, the background, the overlay
and the font (the overlay is not in git either).
`tools/make-titleimage.ps1` turns `artwork/titleimage-source.png` into
`TITLEIMAGE.XBX` / `SAVEIMAGE.XBX`.

## Changes to the samples

Copies of the three samples live in `testers/`. Their changes:

- Release builds with retail XBE flags; no ISO of their own; paths point at
  RXDK-Samples' `Common`.
- `launcher_link.h`: media path, LT+RT+BACK hold, return to launcher.
- Gamepad: page hint also shows the launcher combo.
- Mouse: the three-button combo returns to the launcher (was: dashboard).
- Keyboard: new `exit` console command.
- Mouse: lines under the title say whether older XDK-built apps can read
  the connected mouse too, and how the driver reads it (see "If a mouse does
  not work"). They need an RXDK with `XInputDebugGetMouseInfo` (RXDK-Libs
  branch `usb-mouse-keyboard` on ChrisGPlugs/RXDK-Libs, which also fixes the
  keyboard lock LEDs and mice that would not move or scroll; v1.0.0 used the
  older branch `mouse-boot-leds` with the same fixes); built against an older
  RXDK, they are left out. Releases from v1.1.0 are built on Team Resurgent's
  RXDK-Libs with that branch merged in.
- Each tester prints `INPUTTEST SCREEN <name>` to the debug output.
  The launcher prints `INPUTTEST READY` and `INPUTTEST SCREEN launcher`.

## Licence

GPL-3.0-or-later (see `LICENSE.md`), like RXDK-Samples, which the testers in
`testers/` come from. Those keep their original Microsoft / Team Resurgent
notices.

## Credits

Menu icons, title image and cover images (not covered by the GPL; details in
`artwork/source/CREDITS.md`):

- Gamepad: "Classic Xbox controller S in Vector" by **Nelphine**
  (https://www.deviantart.com/nelphine/art/Classic-Xbox-controller-S-in-Vector-396759622),
  used with credit as the artist asks.
- Keyboard: clipart from HiClipart
  (https://www.hiclipart.com/free-transparent-background-png-clipart-ykpvx),
  free for non-commercial use.
- Mouse: "Dark grey wireless computer mouse with scroll wheel" by
  **muhammad.abdullah** on Magnific
  (https://www.magnific.com/free-psd/dark-grey-wireless-computer-mouse-with-scroll-wheel_426595315.htm),
  free with attribution.
- Cover title font: XBOX Original Bold, (c) Lyric West 2020 (only the
  rendered text is included, not the font).

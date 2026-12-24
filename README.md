# Grainfall

A falling sand game for the PS5 (home-screen app, title ID PPSA84157). Draw sand, water, fire
and explosives on the DualSense touchpad and watch them react.

![Volcano, Demolition, Fireworks and Garden](docs/screenshot.png)
![The map browser](docs/maps.png)

*Pictures from the PC version. Works on a PS5 with firmware 8.40; other firmwares are untested.*

- 35 elements and four tools, with heat, moving air, electricity and explosions
- 640 x 320 grains, 60 steps a second, drawn by the CPU at 1920 x 1080 and up to 120 frames a second
- 106 maps in ten categories, with a browser that shows a picture of each
- Six save slots, automatic save, five steps of undo
- All sound is synthesised; vibration and light bar follow the game

## Controls
| | |
|---|---|
| Touchpad | Draw, one or two fingers |
| Left stick, R2 or Cross | Move the cursor, draw there (R2: harder = more) |
| L2 | Erase |
| Right stick | Wind |
| D-pad, L1/R1 | Element, brush size, group |
| Triangle / Circle | All elements / pick what is under the cursor |
| Square / R3 | Pause / lightning (one step while paused) |
| L3 / Options | Undo / menu (Maps, Save, Load, settings) |

## Installing
Needs a jailbroken PS5 with [ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus) running.
1. Download the zip from [Releases](../../releases) and unpack it.
2. Copy the `PPSA84157` folder to `/data/homebrew/` on the PS5, for example over FTP.
3. ShadowMountPlus adds Grainfall to the home screen.

## Building
Linux with clang, lld, make and Python 3 (`bash tools/doctor.sh` checks); the PC version also needs SDL2.
The first build downloads the PS5 payload SDK and zlib.

`make` builds `dist/PPSA84157`, `make pc` a PC version (SDL2), `make test` runs every check with
sanitizers in parallel, `make art` redraws the home-screen art. Copy the folder to
`/data/homebrew/PPSA84157`; ShadowMountPlus registers it. Saves are in the app's `/download0`,
which goes when the app is removed.

`src/sim.cpp` is the world, `maps*.cpp` the maps (`maps.cpp` has the list), `view.cpp` the picture, `game.cpp` controls and menus, `sound.cpp` the
synthesiser, `store.cpp` files, `ps5/main.cpp` the console side. Don't add tables of pointers: the
PS5 refuses the program (`tools/check-segments.py` catches it).

## Credits
Inspired by [The Powder Toy](https://powdertoy.co.uk) and other falling sand games; no code is shared
with them. Built on [ps5-native-app-boilerplate](https://github.com/drakmor/ps5-native-app-boilerplate)
by BlackBearReloaded. Text: Open Sans, SIL Open Font License 1.1.

Licensed under [GPL-3.0-or-later](LICENSE); see [NOTICE.md](NOTICE.md).

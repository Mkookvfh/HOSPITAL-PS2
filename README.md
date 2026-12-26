# HOSPITAL-PS2

A small hospital management game for the PlayStation 2, drawn in 3D with gsKit.

![Zoomed view of the hospital](docs/screenshot.png)

*The screenshot is rendered by a PC software rasteriser running the game's drawing code, not captured from a PS2.*

## Build

Every push is built by GitHub Actions; download the `HOSPITAL-ELF` artifact from the run.

With Docker (nothing else to install):

```sh
docker run --rm -v "$PWD":/src -w /src ps2dev/ps2dev:latest sh -c "apk add --no-cache build-base && make"
```

With a local [ps2dev](https://github.com/ps2dev/ps2dev) toolchain (`PS2DEV`, `PS2SDK` and `GSKIT` set):

```sh
make
make clean
```

The result is `HOSPITAL.ELF`. Run it from a homebrew launcher on a PS2, or boot the ELF in PCSX2.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move the cursor (follows the screen) |
| L1 / R1 | Choose reception, clinic, ward or floor |
| Cross | Build |
| Circle | Sell the tile for half price |
| Square | Zoom: whole map, medium, close |
| L2 / R2 | Rotate the camera |
| Triangle | Pause |
| Select | Fast speed |
| Start | Menu: save, load, hire, upgrade, music |

## How to play

Patients walk from the entrance to a reception, then a clinic, then a ward. You need a clinic before you can build a ward. A ward cannot be placed on a patient.

Each cure pays cash and gives research points (more for harder illnesses). Spend both in the menu to upgrade a room type, up to level 3:

| Upgrade | Effect per level |
| --- | --- |
| Reception | Patients arrive sooner |
| Clinic | Shorter diagnosis |
| Ward | Shorter treatment and +50 cash per cure |

## Saving

The game saves to the memory card in slot 1 (1024 bytes). Saves from earlier versions still load.

## Source layout

| File | Contents |
| --- | --- |
| `src/main.c` | Startup and frame loop |
| `src/game.c` | Rules: patients, building, money, research |
| `src/save.c` | Memory card |
| `src/audio.c` | Synthesised music and effects |
| `src/render3d.c` | Camera and 3D world |
| `src/fx.c` | Particles and money popups |
| `src/ui.c` | HUD, menu, controls |
| `src/gfx.c` | Pixel font and drawing helpers |

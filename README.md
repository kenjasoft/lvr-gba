# LvR

![LvR screenshot](readme-assets/lvr-screenshot.png)

A two-player minigame compilation for the Game Boy Advance, written in C with the
[Tonc](https://www.coranac.com/tonc/text/) GBA library.

---

## Concept

LvR ("L versus R") is a same-console two-player game. Both players hold the **same
GBA**. Player 1 (Lapis, blue) grips the left side and uses the **L button**. Player 2
(Ruby, red) grips the right side and uses the **R button**. No link cable required.

---

## Minigames

### 1. Fruit Falls
Fruit shakes loose from the trees and falls. Hold your button to run toward the
center; release it to run back to your edge. Catch a fruit by standing under it; if
both players are under it, the closer one catches it. Whoever catches the most fruit
in 30 seconds wins.

### 2. Sleep Sneak
Sneak down the street past a sleeping bad guy. Each press of your button is one
tiptoe step. From time to time he wakes up: the "zzz" disappears and he shakes. Press
your button while he is awake and he stands up, shushes you, and pushes you back.
The first player to reach the end of the street wins.

### 3. Jewel Jaunt
Both players hang from the ceiling of a vault. Hold your button to move along the
ceiling toward the center; release it to drop down on your rope. Touch a blinking
jewel on the way down to grab it. You then climb back up and return to your corner.
Whoever steals the most jewels in 30 seconds wins.

### 4. Raft Rumble
Both players stand on a raft. Mash your button to step toward the center. When the
two players meet, both bounce back toward the edges. The raft gets smaller twice
during the round. Whoever falls off loses.

### 5. Tome Tosser
Each player has a librarian who paces up and down a shelf. Hold your button to back
away; release it to throw a book. The farther back you stand, the higher the throw.
Whoever passes off the most books in 30 seconds wins.

---

## Game Modes

### Level Select
Play any of the five minigames as a single match. After the match, choose **YES!**
to play it again or **NO** to go back to the title screen.

### Tournament
Play the five minigames in one of ten preset orders, chosen at random. The winner of
each minigame gets a point; on a tie, both players get a point. The first player to
3 points wins the tournament. If both players reach 3 points in the same minigame,
the tournament ends in a tie.

---

## Controls

| Input | Title screen | Level select | Try again? | In a minigame |
|-------|--------------|--------------|------------|---------------|
| **L** | Tournament | Previous entry | YES! | Player 1 action |
| **R** | Level select | Next entry | NO | Player 2 action |
| **START** | Confirm | Confirm | Confirm | - |

The minigames use only L and R. What a button does differs per minigame (see above).

---

## Building

The build needs no system-wide install. `scripts/setup.sh` downloads and builds
everything into `.toolchain/` (gitignored).

### Requirements

- macOS or Linux, with `bash`, `curl`, `git`, `tar`, `unzip`, `make` and a host C
  compiler (`cc`). The setup is tested on macOS (Apple silicon). The script also
  supports macOS on Intel and Linux on x86-64 or ARM64, but these hosts are not
  tested (and their toolchain downloads have no pinned checksum).
- `python3`, only for the regression harness.

### Set up the toolchain

```bash
scripts/setup.sh
```

This installs:

| Path in `.toolchain/` | Contents |
|-----------------------|----------|
| `arm-gnu-toolchain/` | Arm GNU Toolchain 14.2.rel1 (`arm-none-eabi-gcc`, newlib) |
| `tonc/` | tonclib 1.4.x from Cearn's `tonc-code.zip`, built from source |
| `gba/` | devkitPro's `gba_crt0.s` and `gba_cart.ld`, plus the glue in `tools/toolchain/` |
| `bin/gbafix` | ROM header fixer, from devkitPro's `gba-tools` |

Every download has a pinned version. Running the script again skips finished steps.

> devkitPro's package server does not allow scripted downloads, so the script
> assembles an equivalent toolchain from upstream sources.

### Build

```bash
make          # builds LvR.gba
make clean    # removes build/ and LvR.gba
```

`LvR.gba` runs in any GBA emulator or on a flash cartridge.

---

## Project Structure

```
LvR/
├── src/
│   ├── main.c            Hardware setup and the scene loop
│   ├── game.h / game.c   Shared state, the Player type, random numbers
│   ├── audio.h / audio.c Sound setup, note helpers, start/end jingles
│   ├── hud.h / hud.c     Text styles, font loading, score display
│   ├── scenes/
│   │   ├── title.c          Intro animation and title screen
│   │   ├── menu.c / menu.h  Two-option menu (title screen, "TRY AGAIN?")
│   │   ├── level_select.c   Level select
│   │   ├── tournament.c     Tournament scoreboard
│   │   └── play_again.c     "TRY AGAIN?" screen
│   └── levels/
│       ├── level.h / level.c  Shared level code: load, scroll-in, clock, end sequence
│       ├── fruit_falls.c      Level 1
│       ├── sleep_sneak.c      Level 2
│       ├── jewel_jaunt.c      Level 3
│       ├── raft_rumble.c      Level 4
│       └── tome_tosser.c      Level 5
├── data/                 Graphics as C arrays (tiles, maps, palettes) + gfx.h
├── img/                  The source images (BMP) for data/
├── scripts/setup.sh      Toolchain setup
├── tools/
│   ├── toolchain/        Linker specs and system glue for the Arm toolchain
│   └── regress/          Regression harness (see below)
└── Makefile
```

---

## Regression Harness

`tools/regress/` checks that a code change does not change what a player sees or
hears. It runs a reference ROM and the new ROM in a headless [mGBA](https://mgba.io/)
with the same scripted button presses, and compares them frame by frame. The default
reference is the 2017 release.

### Set up

```bash
scripts/setup.sh --regress                          # also builds libmgba 0.10.5
mkdir -p reference
git show 708cefa~1:LvR.gba > reference/LvR.gba      # the 2017 ROM, from git history
```

### Run

```bash
make regress
```

This builds `LvR.gba` and replays all 88 scenarios in `tools/regress/inputs/`. The
scenarios cover the intro, the menus, every minigame with idle, held, mashed and
random input, play-again, and full tournaments. Each scenario passes when, on every
frame, the picture, the sprite table, the palettes, the video registers, VRAM and the
sound register writes are the same as the reference. (VRAM that no player can see
does not count: the unused screenblock 30, and the style of blank text cells.)

The harness allows one kind of difference: scene loads may take fewer frames than in
the reference. The rest of the run is then compared with that frame offset.

### After the bug fixes

The current code fixes several gameplay bugs of the 2017 release.
Against the 2017 ROM, the scenarios that run into those bugs now differ by design.
To check a new change, compare with a ROM of the last build you accepted:

```bash
cp LvR.gba /tmp/accepted.gba      # before you change the code
make regress REF=/tmp/accepted.gba
```

Reference traces are cached per reference ROM, so switching `REF` is safe.

### Files

| File | Purpose |
|------|---------|
| `replay.c` | Runs a ROM with an input script and writes a per-frame trace of hashes. Options: `--shots` (screenshots), `--dump` (memory dumps), `--busy` (frames that overran or wrote to video memory mid-frame), `--sndlog` (every sound register write), `--align` (follow a reference trace). |
| `compare.py` | Compares reference and candidate traces and reports each difference. |
| `gen_inputs.py` | Generates the scenarios in `inputs/`. |

For more detail, run `make -C tools/regress run ROM=$PWD/LvR.gba ALLOW_LOAD=1 VERBOSE=1`.

---

## Graphics

The images in `img/` were converted to C arrays with
[Usenti](https://www.coranac.com/projects/usenti/). The arrays are in `data/`, with
one file per scene, exactly as the 2017 release shipped them. The one exception is
the title screen logo: `title-screen-logo.bmp` ("kenjasoft") replaces the 2017 "q"
logo, which is removed from `title-screen-sprite.bmp`.

To change a graphic:

1. Edit the BMP in `img/`.
2. Export it from Usenti with the settings below.
3. Replace the matching arrays in `data/`, and update the lengths in `data/gfx.h` if
   they changed.

Usenti names the arrays after the export file name. To keep the names that the code
uses, tick **name** in the export dialog and type the name the arrays already have,
for example `level1Background` for `level-1-background.bmp` (this gives
`level1BackgroundTiles`, `level1BackgroundMap` and `level1BackgroundPal`).

Usenti settings for background images:
![Usenti settings for converting background images](readme-assets/background-export.png)

Usenti settings for sprite images:
![Usenti settings for converting sprite images](readme-assets/sprite-export.png)

The title screen logo (`title-screen-logo.bmp`, name `titleScreenLogo`) uses the
sprite settings with three changes: **bpp 4**, **Pal num 16** and **Meta 8** (8x8
tiles, for 64x64 sprites). The 256x64 image
becomes four 64x64 sprites, one for each 64-pixel column. Each column of the image is
the same column of the screen.

> Every BMP in `img/` gives the same picture as the shipped arrays, but the palette
> order in some BMPs is different. A new export can give the same colors at different
> palette indices, so `make regress` can report palette and VRAM differences that no
> player can see. Check the result in the harness before you replace an array.

---

## Technical Notes

These may be useful if you use this project as a reference for your own GBA game.

### Video

- **Mode 0** (tiled backgrounds) with two layers. BG1 shows the level background:
  8bpp tiles and a 64x32-tile map (512x256 pixels). BG0 is the 4bpp text layer.
- Sprites use **8bpp tiles and 1D mapping**. The one exception is the title screen
  logo: four 4bpp sprites whose tiles follow the 8bpp title sprites and whose colors
  are in OBJ palette bank 15. The game keeps a copy of OAM in RAM
  (`oamBuffer[128]`) and copies it to OAM with `oam_copy` once per frame.
- Sprites are hidden by setting `ATTR0_HIDE` in attr0.
- Animations are laid out in the sprite sheet. Each object has a `startFrame` (the
  first tile of the animation) and a `cursorFrame` (the current frame, 0 or 1).
- **Flipped sprites.** The original source wrote `ATTR1_AFF_ID(40)` for a flipped
  16x16 sprite. Tonc's `ATTR1_AFF_ID(n)` does not mask `n`, so `ATTR1_AFF_ID(40)` is
  `40 << 9 = 0x5000`, which is `ATTR1_HFLIP | ATTR1_SIZE_16`. No affine matrix is
  involved. The refactored code names it `OBJ_16_FLIPPED`.
- The code builds attr1 as `flags + x`. That is only safe for 0 <= x < 512: a negative
  x borrows from the flag bits and clears the flip bit. Sprites that can move off the
  left edge use `flags | OBJ_X(x)` instead.
- Scene loads copy graphics to VRAM with `memcpy32` between `VBlankIntrWait` calls.

### Text and HUD

- Text uses Tonc's tile-map text (`se_puts` / `se_clrs`) on BG0.
- Each text style (for example blue with an orange shadow for player 1's score) is a
  4bpp palette bank with the text and shadow colors. The `FONT_*` value of a style is
  its screen-entry base, so the palette bank selects the colors.
- The font tiles are unpacked once per scene. `FONT_SHADOW` unpacks each pixel as
  `0xEF`: the low nibble draws the pixel in color 15, and the high nibble spills into
  the next pixel as color 14, which draws the shadow.
- The HUD is not redrawn every frame. `se_clrs` erases a string before `se_puts`
  writes the new one at the same position.

### Levels

- A level loads, waits 20 frames, then scrolls BG1 in from the right: `REG_BG1HOFS`
  goes from 0 to 256 in steps of 8. Then the players move into place and the start
  jingle plays.
- The clock (`timer`) counts down once every 64 frames.
- When time is up (or a player wins Sleep Sneak or Raft Rumble), both players walk to
  the podium, the winner is shown, and the end jingle plays.

### Audio

- Only sound channel 1 (square wave) is used.
- A sound effect is a single write: `REG_SND1FREQ = SFREQ_RESET | SND_RATE(note, octave)`.
- The start and end jingles are four notes, played from a countdown timer
  (`startJingleTimer` / `endJingleTimer`).

### Random Numbers

- `getRan(factor)` reseeds Tonc's generator on every call with
  `sqran(++seed + frame * factor)`, then returns `qran()`. The result depends on how
  many times `getRan` was called before and on the frame count of the current scene.

### Scene Flow

- Each scene is a function with its own `VBlankIntrWait` loop. It returns the next
  scene: 0 for the title screen, 1-5 for a minigame. `main` runs the returned scene.
- Some scenes call the next scene directly instead of returning: the title screen
  starts the tournament or level select, level select starts the chosen minigame, and
  a minigame shows the tournament scoreboard or "TRY AGAIN?". The returned value then
  passes back up the call chain to `main`.

---

## License

This project is licensed under the **MIT License**. See the [LICENSE](LICENSE.md) file for more details.

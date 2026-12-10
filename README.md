# LvR

<p>
  <img src="readme-assets/lvr-title.png" alt="LvR title screen" width="360">&nbsp;&nbsp;&nbsp;&nbsp;
  <img src="readme-assets/lvr-tome-tosser.png" alt="Tome Tosser minigame" width="360">
</p>

A two-player minigame compilation for the Game Boy Advance, written in C with the
[Tonc](https://www.coranac.com/tonc/text/) GBA library.

I first released LvR in 2017 under the name "quisseh". Copies of that version can
still be found online under that name.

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
lvr-gba/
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
├── readme-assets/        Screenshots for this README
├── scripts/setup.sh      Toolchain setup
├── tools/
│   └── toolchain/        Linker specs and system glue for the Arm toolchain
├── LICENSE               The MIT license (code only; see License below)
└── Makefile
```

---

## Graphics

The images in `img/` were converted to C arrays with
[Usenti](https://www.coranac.com/projects/usenti/). The arrays are in `data/`, with
one file per scene.

To change a graphic:

1. Edit the BMP in `img/`.
2. Export it from Usenti with the settings below.
3. Replace the matching arrays in `data/`, and update the lengths in `data/gfx.h` if
   they changed.

Usenti names the arrays after the export file name. Each BMP has the name of its
arrays, so export it under the same name. For example, `level1Background.bmp`
exported as `level1Background.c` gives `level1BackgroundTiles`, `level1BackgroundMap`
and `level1BackgroundPal`.

Usenti settings for background images:

![Usenti settings for converting background images](readme-assets/background-export.png)

Usenti settings for sprite images:

![Usenti settings for converting sprite images](readme-assets/sprite-export.png)

The title screen logo (`titleScreenLogo.bmp`) uses the sprite settings with three
changes: **bpp 4**, **Pal num 16** and **Meta 8** (8x8 tiles, for 64x64 sprites). The
256x64 image becomes four 64x64 sprites, one for each 64-pixel column. Each column of
the image is the same column of the screen.

> Every BMP in `img/` gives the same picture as the arrays in `data/`, but the palette
> order in some BMPs is different. A new export can put the same colors at different
> palette indices. Check the result in an emulator before you replace an array.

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
- **Flipped sprites.** `OBJ_16_FLIPPED` is the attr1 value for a flipped 16x16 sprite:
  `ATTR1_HFLIP | ATTR1_SIZE_16` (0x5000). No affine matrix is involved.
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

## Credits

The game and its art are by kenjasoft.

The game text uses the font that comes with tonclib, by Jasper Vijn (Cearn). The font
is not in this repository; `scripts/setup.sh` downloads tonclib.

---

## License

The code is under the MIT license. This covers `src/`, `data/gfx.h`, `scripts/`,
`tools/`, the `Makefile`, and this README. See [LICENSE](LICENSE).

The images in `img/`, the graphics arrays made from them in `data/` (every file except
`data/gfx.h`), and the game screenshots in `readme-assets/` (`lvr-title.png` and
`lvr-tome-tosser.png`) are © 2017 kenjasoft, all rights reserved.

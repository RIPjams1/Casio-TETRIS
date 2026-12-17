# Casio Tetris for Casio fx-CG50

A falling-block puzzle game you can put down halfway through a move. Save before switching to another calculator app, then reopen Casio Tetris and press **SHIFT** to continue.

[Get CTETRIS.g3a](CTETRIS.g3a) · [Controls](#controls) · [Build from source](#build-from-source)

![Casio Tetris gameplay with a landing guide and next-piece preview](game.png)

## Install

1. Open [CTETRIS.g3a](CTETRIS.g3a) and choose **Download raw file**.
2. Connect the calculator over USB, select **USB Flash** and copy the file to the top level of the calculator drive.
3. Safely eject the drive, disconnect the cable and launch **Casio Tetris** from the main menu.

When upgrading from Drift, back up your saves and replace the old `Drift.g3a` with `CTETRIS.g3a`. For later updates, replace only `CTETRIS.g3a`. Keep `DRIFT0.SAV` and `DRIFT1.SAV` together. Casio Tetris alternates between these files and checks each save after writing it. Back up both before upgrading.

## Controls

| Key | Action |
| --- | --- |
| SHIFT | Start, resume or rotate |
| ← / → | Move |
| ↓ | Fall faster |
| ↑ | Drop and lock immediately |
| F1 | Pause and open settings, or go back |
| F2 in settings | Switch pages |
| F3 in settings | Start over after confirmation |
| MENU or EXIT | Save and leave |

Wait for **SAVED** before switching apps. If the screen stays open, press **MENU** again. If saving fails, press **MENU** to retry. F6 leaves without saving.

## Customise a game

Press **F1** and use ↑ / ↓ to select a setting and ← / → to change it. Press **F2** for **Style + Board**. Try any of 16 themes with five block palettes, four tile styles and three fonts.

![Lava, Glacier, Paper and Sakura theme previews](themes.png)

The default board is 10 × 20 with seven classic four-cell pieces. Choose 8 × 16, 6 × 12 or 10 × 16 for a smaller board. Board size takes effect on the next game. Changing the piece set updates the next piece immediately. Mini uses two- and three-cell pieces, Mixed combines Mini and Classic, Five uses five-cell shapes and All combines every set.

On the gameplay page, change the speed, grid contrast, landing guide, lock time, row animation, next-piece preview and movement repeat rate. Save with **MENU** to keep changes.

## Build from source

The build uses GNU Make, Python 3 with Pillow, DejaVu Sans and Sans Mono fonts, a SuperH GCC cross-compiler, and the Prizm SDK with libfxcg and mkg3a. Set the SDK directory and compiler prefix to match your installation.

```sh
make SDK=/path/to/sdk CROSS=/path/to/bin/sh-elf-
```

Run `make test` with a native C compiler supporting the undefined behaviour and bounds sanitizers. The tests use simulated calculator storage and a 384 × 216 framebuffer. They cover movement, line clears, interrupted saves, old save formats and settings. Hardware key handling and USB transfers require separate checks on a calculator.

The bitmap text and menu icons use DejaVu fonts. See [font notices](FONT-LICENSE.txt).

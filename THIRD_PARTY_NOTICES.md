# Third-party notices — DF4TECH Pocket Console

Audit / modifications: **2026-12-01**. This is a port, not an assertion of
original authorship of the games. Full upstream snapshots needed for comparison
are in `third_party/{snake,tetris,breakout}`; those files are **not** compiled.
The original algorithms are adapted in `src/games/`. Exact audited SHAs and
repository metadata: [`docs/research/repositories.json`](docs/research/repositories.json).

## Game code actually reused

### Snake — Valters Mednis
- Project: <https://github.com/vmednis/arduino-snake-game>
- Copyright (c) **2020 Valters Mednis**. License: **MIT**.
- Original files: `snake.h`, `snake.cpp`, `fruit.h`, `fruit.cpp`, `position.h`,
  `position.cpp`; original loop in `snake-game.ino` supplies the grow/advance/fruit sequence.
- Used as: corresponding files in `src/games/snake/`; `snake_game.cpp` is a new
  platform adapter around the original classes and loop sequence.
- Changes: replace heap-allocated row pointers with a fixed 16×8 array (also
  removes the upstream unfreed outer pointer), add reset/const accessors and
  capacity guard; empty/full-board fruit guard; replace GPIO interrupts/U8g2
  renderer/blocking delay with common input, dirty-cell TFT renderer and 150ms scheduler.
  Unsigned position wrap and original turn/body-age algorithm retained.
- Full required copyright, permission and disclaimer: [`third_party/snake/LICENSE`](third_party/snake/LICENSE).

### Tetris — Mhage
- Project: <https://github.com/MhageGH/esp32_ST7735_Tetris>
- Copyright (c) **2017 Mhage**. License: **MIT**.
- Original file: `esp32_ST7735_Tetris/esp32_ST7735_Tetris.ino`.
- Used as: `src/games/tetris/tetris_game.cpp` retains `Point`, `Block`, seven
  rotation tables, `PutStartPos`, `GetSquares`, `DeleteLine`, `ReviseScreen`.
- Changes: remove Wi-Fi AP/UDP/UART controls, back buffer, bundled old display
  driver and images; add GPIO events, deterministic 50ms scheduler (gravity every
  ten ticks), 6px cell renderer, score of 100/cleared line, state reset/lifecycle.
  Rotation table is const/flash. Fix duplicated top row on line clear, insert
  valid spawned piece immediately, stop without overwriting occupied spawn cells.
- Full required copyright, permission and disclaimer: [`third_party/tetris/LICENSE.txt`](third_party/tetris/LICENSE.txt).
- Upstream `AUTHORS.txt` says `Copyright (c) 2016 Adafruit`; it is retained alongside
  the original sketch. Its bundled modified Adafruit driver and image headers
  are **not used or redistributed here**. Current upstream Adafruit library is a separate dependency.

### Breakout — Alexey Dynda's Arkanoid8 example
- Project: <https://github.com/lexus2k/ssd1306>
- Original example: `examples/games/arkanoid8/`.
- Example source notice: Copyright (c) **2018, Alexey Dynda**, **MIT**;
  repository notice: Copyright (c) **2016–2019, Alexey Dynda**, **MIT**.
- Files used: `arkanoid8.ino`, level data in `levels.cpp`, constants in `levels.h`.
- Used as: `src/games/breakout/breakout_game.cpp` retains `movePlatform`,
  `checkBlockHit`, `checkPlatformHit`, `checkGameAreaHit`, `moveBall`,
  `battleFieldLoop`, `loadLevel`, `startBattleField`, and all three level maps.
- Changes: local minimal point/rectangle adapter replaces NanoEngine types;
  remove NanoEngine callbacks and intro/bitmap assets; keep 64×64 logical field,
  ×2 TFT render, original fixed-point motion and collision response. Add 22ms
  scheduler, three lives/game-over, uint32 score, static redraw caches.
  Fix final-level index (`MAX_LEVELS-1`), bound collision retries at eight,
  require downward motion for paddle hit to avoid sticky multiple bounces.
- Full repository license: [`third_party/breakout/LICENSE`](third_party/breakout/LICENSE).
  Full 2018 MIT notice also remains in the three original example files.
- The name here is a descriptive genre label; no commercial game ROMs, logos,
  title bitmap, sprites or proprietary assets are included.

## Linked runtime dependencies (downloaded, not vendored)

| Project / author | Version / license evidence | Use / changes |
|---|---|---|
| [Adafruit ST7735 and ST7789 Library](https://github.com/adafruit/Adafruit-ST7735-Library/tree/1.10.4), Limor Fried/Ladyada for Adafruit Industries | 1.10.4; upstream `Adafruit_ST77xx.h` and README declare MIT with retention of introductory text | ST7735 hardware SPI; unmodified; original required introductory text retained in `third_party/licenses/Adafruit_ST7735-README.txt` |
| [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library/tree/1.11.11), Adafruit Industries | 1.11.11; BSD-2-Clause, Copyright (c) 2012 Adafruit Industries. All rights reserved. | primitive drawing / built-in font / SPITFT; unmodified; full notice in `third_party/licenses/Adafruit_GFX-BSD.txt` |
| [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO/tree/1.16.1), Adafruit Industries | 1.16.1; MIT, Copyright (c) 2017 Adafruit Industries | SPI transaction support; unmodified; full notice in `third_party/licenses/Adafruit_BusIO-MIT.txt` |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32/tree/2.0.17), Espressif Systems / Arduino and contributors | 2.0.17; LGPL-2.1-or-later core, per-file notices apply | Arduino, SPI, USB CDC, Preferences; unmodified; license copied to `third_party/licenses/Arduino-ESP32-LGPL-2.1.md` |

Arduino-ESP32 contains ESP-IDF components and prebuilt libraries under additional
licenses (including Apache-2.0, BSD and Espressif binary-library terms). Retain
that dependency's per-component notices and SDK licenses in any binary-release
bundle. Do not treat the entire linked firmware/toolchain as MIT just because
the new application/game portions are MIT. Toolchain/runtime license exceptions
and dependency licenses remain applicable.

## Redistribution checklist

- Include this file and the referenced full notices with source and binary releases.
- Retain original attribution in source; mark changes (done in port headers and above).
- Publish the exact source revision and locked dependency versions with build/flash
  instructions. For LGPL static linking, provide the corresponding library source
  and material permitting users to modify/rebuild/relink the library (e.g. complete
  rebuildable application source plus library sources/build scripts, or relinkable
  application object files). Do not enable secure-boot restrictions preventing replacement.
- For a shipped binary, archive the actual dependency license inventory, SDK sources
  and notices from that build. CI test artifacts alone are not a production/compliance release package.
- No code from a repository with missing/unclear permission was imported. Rejected
  candidates are references only in `docs/RESEARCH.md`.
- New code is MIT (`LICENSE`). No external graphics, music, ROMs or fonts beyond
  Adafruit GFX's built-in font are copied into the application.

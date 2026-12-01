# PHASE 2–3 — Source-first research and selection

Audit date: **2026-12-01**. This research preceded writing game adapters. Source
was downloaded to a temporary research area; only selected, licensed originals
were copied into this repository. No game here was generated from scratch and
presented as an upstream port.

## Scope, evidence, limits

GitHub CLI repository searches included `ST7735`, `ESP32-game`, `arduino-tetris`,
`arduino-game-console`, `arduino-snake`, `arduino-pong`, `ESP32-C3`, `arduboy`,
`espboy`, `arduino racing`, `arduino memory game`, `arduino-space-invaders` and
`esp32-space-shooter`. Shallow source clones, README/config inspection, license
files **and per-file notices** were used, not only repository descriptions.
Multiple-word AND queries returned no results in some cases; broader terms
provided alternatives. This is a broad initial audit, not an exhaustive index
of every game online.

Sandbox outbound access is limited to GitHub and package registries. GitLab,
external forums, manufacturer's PDF sites and most community articles could
not be independently fetched. Official Espressif source/docs and community
repositories mirrored on GitHub were used. External README links were **not**
treated as verified evidence. No GitLab/forum research success is claimed.

Authoritative snapshot of API metadata (author handle, URL, language, last push,
archive status, detected license and audited commit):
[`research/repositories.json`](research/repositories.json). API license detection
can be null even when individual files are licensed: source review takes precedence.
Last push is only an activity signal; not a guarantee of active support.

## Candidate technical audit

**RAM/flash below are source-derived observations, not complete firmware size
measurements**. Full upstream firmware RAM/flash and peak stack/heap were not
built/measured. NR = not reported/measured; it is not zero. All candidate C3
compatibility assessments below are provisional source-level judgments only.

| Repository / developer | Language, framework, target and display observed | Resources / dependencies found | License audit, conflicts, port difficulty / decision |
|---|---|---|---|
| [vmednis/arduino-snake-game](https://github.com/vmednis/arduino-snake-game) — Valters Mednis | C++; Arduino; ESP32; U8g2 SSD1306 I²C 128×64 | 16×8 body-age grid: 128 bytes plus 16 row allocations/pointers upstream; U8g2 `_F_` display buffer 1024 bytes; flash NR. `Arduino`, U8g2, interrupt button macro | MIT in LICENSE. Low–medium: replace renderer and interrupts; no SD, platform-independent logic. **Selected first**, retaining six core files; static grid fixes heap churn/leak. Not a drop-in C3/TFT sketch. |
| [MhageGH/esp32_ST7735_Tetris](https://github.com/MhageGH/esp32_ST7735_Tetris) — Mhage | C++ `.ino`; Arduino ESP32; ST7735 128×160 with custom rotated image transport | `backBuffer[80][160]` RGB565 = 25,600 B; `screen[10][20]` int = 800 B on 32-bit; image assets flash NR; old bundled Adafruit driver, SPI, WiFi, WiFiUDP | MIT LICENSE.txt; AUTHORS mentions Adafruit driver. Medium: UDP/UART controllers, old driver/pins and unpaced gravity conflict. **Selected core only**; remove back buffer/images/network, fix line/spawn handling. |
| [lexus2k/ssd1306](https://github.com/lexus2k/ssd1306) — Alexey Dynda, `examples/games/arkanoid8` | C++ example; Arduino multi-MCU (AVR/ESP8266 shown); SSD1331 96×64 default, NanoEngine8; repo also supports ST7735 | 8×5 block bytes; three level maps 120 bytes; fixed-point ball; tile engine, analog ZKeypad upstream; full app RAM/flash NR | MIT both example and root. Medium: do **not** assume current NanoEngine transport compiles on C3. **Selected physics and levels**, replaced renderer/keypad with lightweight adapters; no SD needed. |
| Same repo, `examples/games/lode_runner` — Alexey Dynda | C++ Arduino; NanoEngine; OLED and ILI9341 variants; platform/puzzle game | `gameField[24*14]` = 336 B before entities/sprites/canvas; flash NR; multi-file game_basic/ninja/sprites and NanoEngine | MIT notices in inspected game files. High vs initial three: larger asset/level/camera interface, LCD-specific layouts. **Deferred platformer**, no code imported. Asset-by-asset review still needed if adopted. |
| [Gamebuino/Gamebuino-Classic](https://github.com/Gamebuino/Gamebuino-Classic) — Aurélien Rodot / Gamebuino | C++ Arduino AVR ATmega328P; PCD8544 Nokia 84×48 monochrome; Pong example | 504-byte monochrome screen; Gamebuino SPI, AVR timers/sound/buttons/bootloader code; full RAM/flash NR | Core LGPL-3.0, example has no separate header: retain applicable project terms and audit scope before reuse. Medium/high to port whole library; isolated Pong algorithm much simpler. **Deferred**, avoids bringing AVR framework into C3. |
| [rosmianto/gamebuino-esp32](https://github.com/rosmianto/gamebuino-esp32) — rosmianto; source credits Aurélien Rodot | C++ Arduino, ESP32 DOIT DevKit v1 in platformio.ini; Gamebuino-META / TFT_eSPI | Vendored Gamebuino-META/TFT_eSPI; EEPROM; device config and display-specific layers; full RAM/flash NR | Main source explicitly LGPL-3.0-or-later, vendored library notices vary; no single top-level license. High dependency/provenance audit burden. **Deferred**, “ESP32 port” is not evidence for C3. |
| [mrt-prodz/ATmega328-Flappy-Bird-Clone](https://github.com/mrt-prodz/ATmega328-Flappy-Bird-Clone) — Themistokle Benetatos | C++ Arduino UNO ATmega328; Adafruit ST7735/GFX; exactly 128×160 | 20ms game tick, direct port input; SPI/GFX/ST7735; full RAM/flash NR | No clear repository permission/license found; author attribution alone is not a license. Technically medium (AVR input/timing), legally **not imported**. Request explicit license or select another. |
| [MateKingGamer/esp32-mini-games](https://github.com/MateKingGamer/esp32-mini-games) — MateKingGamer | C++ Arduino; SSD1306 I²C 128×64; Snake/Tetris/Flappy/2048/Breakout/Frogger/Helicopter/Pacman | Adafruit SSD1306/GFX, Wire, EEPROM, external custom font; 1024-byte display buffer before game arrays; full RAM/flash NR | No clear license found. `config.h`, `snake.cpp`, `tetris.cpp`, `flappy.cpp`, `game2048.cpp` inspected. Pin set includes 20/21 but that does **not** establish safe C3 support. **Rejected for reuse**, including 2048 puzzle candidate. |
| [Circuit-Digest/ESP32-Retro-Game-Console](https://github.com/Circuit-Digest/ESP32-Retro-Game-Console) — Circuit Digest | README describes ESP32 ILI9341 240×320, joystick; checkout Firmware has precompiled retro-go image and ROM/art directories | Binary image + SD-style ROM hierarchy; no editable game implementation found in Firmware; RAM/flash NR | No clear project license found. README feature claims not sufficient source evidence. **Rejected**: source/license/SD mismatch; no ROM/art copied. |
| [ondt/arduino-snake](https://github.com/ondt/arduino-snake) — ondt | C++ Arduino AVR-style 8×8 LED matrix + joystick | LedControl, analog inputs, font data/scrolling, blocking delay; full RAM/flash NR | GPL-3.0 file present. Medium port possible, obligations feasible if whole combined derivative appropriately GPL-licensed. **Not selected** because MIT Snake separates logic/rendering more cleanly, not because GPL is forbidden. |
| [eholk/Arduino-Pong](https://github.com/eholk/Arduino-Pong) — eholk | C++ Arduino; Adafruit SSD1306 SPI OLED; 128×64 gameplay | GFX/SSD1306/Wire/SPI, 16/33ms ticks; buffer ~1024B plus state; flash NR | No license found in single sketch or root. Low/medium technical effort, but **no code imported** pending permission. |
| [ruction/arduino-pong](https://github.com/ruction/arduino-pong) — ruction | C++ Arduino Nano; old SSD1306 API, I²C 128×64; analog paddles | GFX, Wire, legacy SSD1306, analogRead; full RAM/flash NR | No clear license found. **Not imported**; analog controls/old library globals also require adaptation. |
| [corax89/esp8266_game_engine](https://github.com/corax89/esp8266_game_engine) — corax89 | C++ Arduino ESP8266 virtual machine/engine; ILI9341 or ST7735 | CPU interpreter, display, WiFi uploader/OTA, Little-game-engine ROM/memory layers; `settings.h`, `cpu.ino`, `display.ino` candidates; total resources NR | GPL-3.0. High: ESP8266 APIs, launcher/storage/runtime and ROM-license audit. **Deferred engine**; not a lightweight direct C3 game module. No guest ROM imported. |
| [Mike-Kuznetsov/Arduino-Racing-Game](https://github.com/Mike-Kuznetsov/Arduino-Racing-Game) — Mikhail “Mautoz” Kuznetsov | C++ Arduino; LiquidCrystal_I2C 16×2 character LCD, joystick | Coords[16] int array, custom glyphs; EEPROM/Wire/LiquidCrystal_I2C; AVR A4/A5 pins; full RAM/flash NR | GPL-3.0-or-later explicitly in sketch. Medium/high visual redesign for TFT, analog input and save migration. **Deferred racing candidate**; GPL obligations accepted in principle, not silently relicensed. |
| [simonprickett/arduino-memory-game](https://github.com/simonprickett/arduino-memory-game) — Simon Prickett | C++ Arduino; four LED/button Simon-style memory game, no TFT | `unsigned short gameSequence[800]` = 1600 B; Bounce2 and Tone; buzzer on 8; RAM/flash total NR | MIT. Medium: replace LED/Tone with visual TFT cues and common input, timer/audio review. **Good future memory candidate**, not yet ported or compiled for C3. |
| [78/micropixel](https://github.com/78/micropixel) — 78 / contributors | C++/C++23 guest SDK; ESP-IDF 6.1 host; WebAssembly/WAMR; P4/S31/S3 profiles in inspected README | Architecture-specific AOT bundles and board services; no C3 profile in inspected supported-board list; RAM/flash NR | Apache-2.0 for authored parts, third-party exceptions. **Rejected for this baseline engine**: not Arduino/C3/ST7735 lightweight target. No claim it can never be ported. |
| [calebe94/ESPBoy](https://github.com/calebe94/ESPBoy) — E. Calebe | C ESP-IDF older ESP32 NES-console experiment, not Arduino | `main.c` includes nofrendo, legacy ESP event loop, optional storage references; run calls commented out; RAM/flash NR | MIT in software/LICENSE, dependency/ROM licenses separate. **Deferred emulator**: not usable evidence of integrated games on C3; audit nofrendo and legally supplied ROMs separately. |
| [bitluni/ESP32SpaceShooter](https://github.com/bitluni/ESP32SpaceShooter) — bitluni | C++ Arduino classic ESP32; **PAL composite**, 320×240, not SPI TFT | Two-core video task, I²S/DAC output, 4000-sample audio buffer, graphics frame; full RAM/flash NR | No clear open-source license found; “give me a shout-out” is not explicit redistribution permission. **Rejected**: licensing plus C3 lacks classic ESP32 DAC/core1 architecture. |
| [cairay-maker/ESP32-Portable-Arcade](https://github.com/cairay-maker/ESP32-Portable-Arcade) — cairay-maker | C++ Arduino ESP32 WROOM; TFT_eSPI 160×128 landscape; Pong/Flappy/Shooter | TFT_eSprite, analog axes 36/39/34 not available on C3; static enemy/bullet arrays; full frame RGB565 sprite would be 40,960 B if allocated full-size; full RAM/flash NR | No clear license found. **Rejected for reuse**, despite close TFT resolution; joystick pins/font/transport need porting. |
| [jscrane/invaders](https://github.com/jscrane/invaders) — jscrane | C++ Arduino emulated i8080; ESP32/ESP8266/Pico configurations; portrait machine screen rather than 128×160 native | r65emu/i8080/serial_checkpoint, PS/2 keyboard; 1KiB RAM + 7KiB video mapped, embedded ROM arrays; flash total NR | GPL-2.0 file for emulator; historical game ROM rights **not established** by emulator license. **Not selected**: scaling/input/runtime work and separate ROM redistribution risk. |

## Decision

Choose **MIT Snake + MIT Tetris logic + MIT Arkanoid8 physics/levels**. These
have inspectable small algorithms and do not require SD, PSRAM, network,
proprietary ROMs, a second core or AVR assembly in the selected portions.

The original display libraries are not mechanically forced to coexist:
- Snake's U8g2 renderer is a separate layer; its logic files are reused intact
  in structure, with storage/lifecycle fixes. No reason to retain an OLED-only renderer.
- Tetris's custom old Adafruit fork uses `fillImage`, not current API; only that
  output layer/images are replaced rather than modifying library internals.
- Arkanoid's NanoEngine callbacks are removed; its fixed-point physics/level
  functions operate via a small geometry adapter. This avoids bringing an
  unverified old engine transport into the C3 build.

Adafruit ST7735/GFX/BusIO was chosen after inspecting the explicit SPI-class
constructor, hardware-SPI path and generic Arduino architecture declarations.
TFT_eSPI can support ST7735/C3 with the right processor/setup version, but using
a classic ESP32 `User_Setup` is unsafe; not needed here. U8g2's SSD1306 config is
not a color ST7735 driver. LovyanGFX was **not independently cloned/tested** in
this audit and is not claimed verified. No library compatibility is inferred
solely from `architectures=*`.

**Not integrated:** Pong, Flappy, Shooter, Memory, Platformer, Racing and 2048.
Reasons above distinguish license rejection from technical deferral. There are
three actual ports, not ten placeholder names in a launcher.

## Phase gate

Physical phase 5 cannot be performed in this environment. Work after the first
port is **provisional software integration**, not approval to ship or claim
stable handheld performance. Each game has an isolated build configuration,
logic tests, and hardware acceptance checklist. Additional candidates should
not be enabled by default until measured on the actual C3/display.

## Audited revisions and maintenance snapshot

| Repository | Audited revision | Last push (UTC) | Archived |
|---|---|---|---|
| vmednis/arduino-snake-game | `554f09fec45c` | 2021-09-06T09:31:18Z | no |
| MhageGH/esp32_ST7735_Tetris | `b90ded8d9f8b` | 2018-08-14T07:49:44Z | no |
| lexus2k/ssd1306 | `4aa06722b1a3` | 2026-11-23T19:54:00Z | no |
| Gamebuino/Gamebuino-Classic | `ab82e57ec2ef` | 2021-01-29T11:46:48Z | no |
| rosmianto/gamebuino-esp32 | `a1bf1769d1cd` | 2020-02-12T08:41:35Z | no |
| mrt-prodz/ATmega328-Flappy-Bird-Clone | `004319a4da98` | 2017-12-25T14:43:03Z | no |
| Circuit-Digest/ESP32-Retro-Game-Console | `0d196840ee8f` | 2025-08-27T07:25:12Z | no |
| MateKingGamer/esp32-mini-games | `a9b4cfb015a6` | 2025-09-03T01:07:41Z | no |
| ondt/arduino-snake | `295e7883e9a3` | 2020-09-03T14:43:17Z | no |
| eholk/Arduino-Pong | `beecf3958717` | 2014-06-17T02:07:26Z | no |
| ruction/arduino-pong | `b65c763c5a9f` | 2016-12-20T23:42:23Z | no |
| corax89/esp8266_game_engine | `d23560cd5a48` | 2021-04-09T19:35:11Z | no |
| Mike-Kuznetsov/Arduino-Racing-Game | `199f81d8d2d4` | 2024-09-29T19:33:43Z | no |
| simonprickett/arduino-memory-game | `9902e1ea2bf4` | 2022-10-24T12:42:56Z | no |
| 78/micropixel | `ae2c3118797f` | 2026-11-27T14:38:49Z | no |
| calebe94/ESPBoy | `29568b461973` | 2022-02-26T17:29:16Z | no |
| bitluni/ESP32SpaceShooter | `d2ec3a2c816a` | 2018-04-30T19:29:28Z | no |
| cairay-maker/ESP32-Portable-Arcade | `cd2287db86ff` | 2025-12-01T13:44:32Z | no |
| jscrane/invaders | `6ce2872a769b` | 2026-11-30T07:45:15Z | no |

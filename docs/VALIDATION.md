# Validation report — 2026-12-01

## What was actually tested

- **Host:** Linux g++ C++17, AddressSanitizer + UndefinedBehaviorSanitizer;
  production game code, common input/menu/save logic compiled with explicit
  TFT/Arduino/Preferences test doubles. Test doubles are not an ESP emulator.
- **ESP32-C3 target compilation:** real RISC-V GCC via PlatformIO 6.1.18,
  espressif32 6.9.0 / Arduino-ESP32 2.0.17, all pinned display libraries. Four
  configurations built individually in order: Snake, Tetris, Breakout, console.
- **Arduino sketch packaging:** Arduino CLI 1.6.0 compiled a clean sketch-only
  copy with core 2.0.17 and the documented board/library options, **PASS**.
  This validates the Arduino build route, not GUI upload or physical execution.
- **Physical hardware:** **NOT TESTED**. No ESP32-C3/TFT/buttons/battery is
  connected to this environment. No physical flash, screen, measured FPS,
  heap/stack minimum, battery or NVS endurance/power-cycle success is claimed.

## Observed target build sizes

Final build/source snapshot: `a8629964aca53df5278a158c93a010ca823b6150`,
[GitHub Actions run **46596228054**](https://github.com/daff4tech/D4-AI-studio/actions/runs/46596228054),
**overall SUCCESS**: both `firmware` and `arduino-ide-equivalent` passed.
Evidence retrieved from GitHub Checks API and artifact metadata:
[`validation/final-build.json`](validation/final-build.json).
Subsequent documentation-only changes do not change these source/configuration results.

| Environment | Compilation/link | Static RAM (of 327,680 B) | Application Flash (of 1,310,720 B) |
|---|---|---|---|
| snake | **PASS** | 14,476 B (4.4%) | 263,612 B (20.1%) |
| tetris | **PASS** | 15,356 B (4.7%) | 264,672 B (20.2%) |
| breakout | **PASS** | 14,348 B (4.4%) | 263,752 B (20.1%) |
| console (three games, PlatformIO) | **PASS** | **15,828 B (4.8%)** | **268,704 B (20.5%)** |
| console (clean Arduino CLI sketch) | **PASS** | **16,076 B (4.9%)** | **270,526 B (20.6%)** |

The Arduino compiler reports rounded whole percentages (4% / 20%); percentages
above are calculated from its byte counts. The two build systems differ slightly
in build recipes/options, so their size figures are not mixed.

These are linker/static section figures, **not** total runtime RAM use. The RAM
budget is the board/toolchain-reported application budget, not a claim about
all physical SRAM banks. Flash figures exclude separate bootloader/partition
images and unused/filesystem/OTA partitions. No peak heap/stack/FPS inference
is made from the low static figure. All app images fit the default 1.25MiB app slot.

## Firmware artifacts from the successful run

Open [run 46596228054](https://github.com/daff4tech/D4-AI-studio/actions/runs/46596228054)
to download these generated outputs (14-day retention, not committed to Git):

- `df4tech-firmware-and-build-logs`: **10,720,848 bytes** archive; per-environment
  application BIN, ELF, bootloader/partition BIN and logs.
- `df4tech-arduino-firmware-and-log`: **3,416,887 bytes** archive; clean Arduino
  build outputs and log.

The sandbox cannot fetch their external artifact CDN; artifact creation/size and
success were independently read through the GitHub API. Use normal Arduino/PIO
upload as described in BUILD.md rather than flashing an app BIN at address zero.

Earlier diagnostic runs are retained as history, not confused with the final
success: first target macro failure, then PIO success plus an Arduino tool-download
failure ([initial evidence](validation/initial-c3-build.json)), then both paths pass.

## Host regression result

`tools/test_host.sh`: **PASS**, zero ASan/UBSan failures in the executed suite.
Saved output: [`validation/host-tests.txt`](validation/host-tests.txt).

- Input bounce, press/release edges, hold one-shot, release/re-arm, 32-bit millis
  wrap, and application pin uniqueness.
- Snake initial body, anti-reversal, buffered direction behavior, wall death,
  reset, fruit placed only on empty cells, bounded growth.
- Tetris all seven shapes/rotations at bounds, multiple full rows/top-row reset,
  floor lock, occupied-spawn game over, millis wrap.
- Breakout last-level bounds, block removal and scoring, three misses end a run,
  no upward paddle re-collision.
- NVS test double verifies 10,000 unchanged-score calls create **no additional
  writes**, high score survives constructing another SaveManager, rotation
  writes only when changed, cancel/default reset behavior, error latch.
- Menu boot/main/select, launch, pause/resume/restart/exit, reset confirmation.
- Soak: **100 launches per game**, **334,156 update-loop iterations** across
  all three games, deterministic pseudo-random controls; TFT primitive calls
  assert coordinates stay inside 128×160. This is algorithm/bounds stress,
  **not 334,156 physical frames** and not a real-time performance benchmark.

## Errors found and disposition

| Error / limitation | Result |
|---|---|
| Local PIO install: registry unavailable; GitHub release redirects to disallowed asset host | Cannot compile locally here; added GitHub Actions target builds rather than claiming native tests are C3 builds |
| First real target build: helper named `bit()` collided with Arduino's `bit(b)` macro | Renamed helper `keyBit()`, included real macro in test double, rebuilt all four target configurations successfully |
| Initial host Breakout assertion selected an empty tile in final level | Corrected fixture to an occupied tile; production collision logic unchanged for this test issue |
| Host warnings: possible text truncation / misleading one-line test loops | Increased status buffer and clarified test loops; clean subsequent host build |
| Upstream Snake heap row allocations + missing delete of outer row pointer | Fixed static storage and reset; reused turn/advance/grow logic |
| Upstream Tetris copied uncleared top row and overwrote occupied spawn cells; no score | Clear top row, stop on blocked spawn, add common score; preserve shape/movement logic |
| Upstream Arkanoid8 final-level `MAX_LEVELS` index and unbounded collision retries | Clamp to `MAX_LEVELS-1`, limit retry work, downward-only paddle hit; covered by tests |
| First Arduino CLI job: upstream mkspiffs archive download returned HTTP 618 | Added optional CI cache refresh with official SHA-256 and byte-count validation; clean Arduino compilation then PASS, no fake installed tools/checksum bypass |
| Full GitHub log/artifact CDN not accessible inside sandbox | Size/error evidence retrieved from GitHub Checks API; run artifacts remain accessible through GitHub browser UI |

## Phase ledger

| Phase | Work / build status | Hardware acceptance |
|---|---|---|
| 1 Hardware/GPIO | Audit complete, explicit SPI/USB/pin config; see WIRING | Pending continuity/panel/power/UART21 safety test |
| 2 Research | 19 actual repositories cloned/inspected, official docs/API metadata; no firmware build applies to research-only phase | Not applicable |
| 3 Selection/license | Three MIT source sets selected, exact SHAs/originals/notices; no unsupported upstream compatibility claim | Not applicable |
| 4 First game | Snake port, host tests, isolated C3 build PASS | **Pending** |
| 5 Physical first-game test | **BLOCKED: no physical hardware access** | **Not performed** |
| 6 Menu/launcher | Provisional software implementation, menu tests and integrated target build PASS | Pending |
| 7 Additional games | Provisional Tetris/Breakout ports, per-game logic tests and isolated C3 builds PASS before combined build | Pending per game |
| 8 Optimization | Static state, partial rendering, reduced buffers, bounded loops; target size measured | FPS/heap/stack/long-run performance pending |
| 9 Final validation/docs | Reproducible builds, notices, source audit and checklist provided | Production release/signoff **not approved** |

Because phase 5 is blocked, phases 6–9 are explicitly **software-only provisional
work**, not a claim that the strict physical gate was passed. No additional
unreviewed game code was integrated merely to reach a count of ten.

## Hardware acceptance checklist (fill with real observations)

Record board revision/flash ID, TFT panel label/tab/init constant, firmware SHA,
USB/core version, power supply, test date/operator, heap/stack logs and results.
Start with **snake** environment, not the integrated firmware.

- [ ] Verify board flash capacity (4MB assumption), no PSRAM requirement, USB18/19.
- [ ] Unpowered continuity: pin mapping, no shorts, common ground; GPIO21 series
      resistor fitted; no UART adapter attached to GPIO20/21.
- [ ] 3.3V rail/backlight current and polarity; protected external battery power
      path; no direct 4.2V cell or USB backfeed.
- [ ] Cold boot/reset repeatedly with A/RIGHT held; no unsafe GPIO21 contention,
      no unexpected boot mode or TFT corruption.
- [ ] Check all screen edges, red/green/blue/white, INITR tab, offsets, inversion,
      both 0°/180° settings and power-cycle persistence. Rotation doesn't remap buttons.
- [ ] Check all five buttons independently, bounce/repeat behavior and simultaneous
      LEFT+RIGHT pause; release/re-arm; A never accidentally pauses.
- [ ] Snake: grow, anti-reverse, wall/body death, fruit never inside body, full-board
      win, repeat restart/exit; first physical signoff before default integration.
- [ ] Tetris-only: all rotations, left/right bounds, bottom lock, multiple lines,
      spawn obstruction, soft drop, pause/resume/restart at fast input.
- [ ] Breakout-only: wall/paddle/brick collisions, three misses, all three levels
      and final-level repeat; no sticky/escaped ball after long runs.
- [ ] Integrated selector/icons, high-score pages, About credits, settings and
      Cancel/Confirm reset; repeat hundreds of transitions and game switches.
- [ ] Record scores, restart/power-cycle, confirm persistence and unchanged lower
      scores. Exercise NVS full/write-failure handling safely on a test device.
- [ ] Power interruption during a key update doesn't corrupt namespace; document
      that multi-key score reset can be partially applied across a power loss.
- [ ] Capture runtime free/min heap and stack high-water marks over >=30 minutes
      per game + repeated launcher transitions; ensure no sustained degradation.
- [ ] Measure actual frame/update times and worst-case input-to-display latency,
      adjust SPI clock/wiring if unstable (do not claim 30FPS based only on scheduler).
- [ ] Validate standalone battery boot without USB attached and planned power
      management separately; charging/voltage cutoff is outside this firmware.

Any unchecked item above is **not passed**. Physical tests are not replaced by
CI, snapshots, screenshots, renderer test doubles or compilation.

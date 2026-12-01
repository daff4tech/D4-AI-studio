# Architecture and port map

```
DF4TECH_POCKET.ino          Arduino entry sketch (setup/loop in src/main.cpp)
platformio.ini             four pinned ESP32-C3 build environments
src/
  main.cpp                 USB diagnostics + non-blocking console loop
  core/                    shared public headers (Arduino staging-safe)
    config.h               pins, timing, version and registry capacity
    game_interface.h       init/update/draw/handleInput/exit + metadata/status/icon
  display_manager.cpp      ST7735 hardware SPI, 128x160, primitives, text
  input_filter.cpp         pure debounce/edge/chord reducer, rollover-safe time
  input_manager.cpp        INPUT_PULLUP GPIO sampling
  game_manager.cpp         static factory registry; single-game build filtering
  menu_system.cpp          boot/menu/selector/scores/settings/about/pause/over/reset
  save_manager.cpp         Preferences NVS, stable game IDs, changed-only writes
  games/{snake,tetris,breakout}/  independently wrapped upstream game logic
third_party/               originals for comparison + licenses, not compiled
test/                      host tests and explicit hardware test doubles
tools/                     host and CI/Arduino build helpers
docs/                      audit, build, wiring and validation
```

## Lifecycle / scheduling

`Game` exposes the requested five lifecycle operations and metadata/status.
Objects are static function-local instances; no per-frame `new`, `delete`,
Arduino `String` concatenation, full RGB framebuffer, wireless service, SD or
PSRAM. `init()` resets all play state and render caches; `exit()` drops transient
controls without freeing shared resources. `score()` is monotonic per run;
`over()` selects the common Game Over screen. Games do not own TFT init, GPIO
pin modes or NVS. All stateful upstream globals are isolated in namespaces or a
class so sketch-global names do not collide.

The main loop polls every pass and calls `yield()`. Rendering is capped to about
30 frames/sec; game clocks are independent: Snake 150ms/move, Tetris 50ms/tick
with 500ms gravity, Breakout 22ms/tick (~45 updates/sec). Millis comparisons use
unsigned differences. No blocking `delay()` exists in application gameplay or
boot animation. TFT/controller library initialization may delay at startup.
No catch-up burst is attempted after a stall: gameplay may slow under a long
stall rather than running many invisible updates. Actual response/FPS must be
measured on hardware.

Pause: LEFT+RIGHT held 700ms; stops **updates**, retains state. Resume clears and
redraws game from current state. Restart first records the outgoing score, then
calls init. Exit records score once and returns to selector. Natural game over
records once and presents restart/exit. New game selection never reinitializes
SPI/NVS or modifies GPIO. A isn't overloaded as pause, so Tetris can rotate.

## Rendering and RAM

- Snake: original 16×8 body-age array (128 bytes), 128-byte cell-state cache;
  fixed 8×12 visual cells, dirty updates only, no shadow RGB framebuffer.
- Tetris: 10×20 int board = 800 bytes on C3; 200-byte cell cache; original rotation
  table is const, stored in flash by the ESP toolchain. 6px cells occupy 60×120,
  leaving room for common header. The original 25,600-byte back buffer is gone.
- Breakout: 8×5 bytes of brick state and 40-byte render cache, fixed-point ball,
  tiny geometry adapter, 120-byte const levels; ×2 render of the original 64×64
  playfield. Erase only old paddle/ball and changed bricks; redraw brick under
  the erased old ball. Level/lives/header redraw only when changed.
- Menus: clear only on state/selection change; selector icons are geometric
  primitives authored here, no copied brand art or sprites. Five visible entries
  per page; selector and scores scroll by page when navigating.

These are selected array sizes, **not total module/linker memory estimates**.
TFT/GFX/USB/FreeRTOS/NVS and C++ state contribute additional memory. Allocation
inside runtime libraries can still occur. See the measured linked sizes and
runtime-measurement limitations in VALIDATION.md.

## Save policy / settings

Preferences namespace `df4pocket`; keys `snake`, `tetris`, `breakout`, `rotation`.
Game IDs are stable, not menu indices or display names. Read once at startup;
high scores cached in RAM and written **only** at game over/restart/exit when
strictly improved. No periodic/per-frame NVS score writes. Orientation saved
only on actual change. A failed open/write latches NVS error until reboot;
console continues playing but displays `NVS ERROR: no save`. No automated retry
loop wears flash. Settings expose 0/180 orientation only. Brightness and sound
are honestly unavailable. Score reset requires a confirmation whose default is
Cancel; no namespace clear that would delete unrelated settings.

Reset affects games present in the current build; a single-game test build resets
only that game, while the default console resets all three.

Individual NVS key writes use Preferences/NVS atomicity, but resetting several
keys is **not one transaction**: a power cut can leave a partial score reset.
Unfinished scores can be lost if power is cut before a run ends/exits. No
last-game autolaunch is implemented; it is optional and avoids surprise boot.
No charge/battery monitor exists.

## Adding a fourth game (do not rewrite console)

1. Audit code AND assets/license; record exact SHA and dependencies. Add notices
   and only licensed originals in third_party. Do not accept a GitHub visibility
   setting or stars as permission.
2. Add a separate `src/games/<id>/` port implementing Game and a factory.
   `init()` must reset every field for hundreds of re-entries; use bounded static
   storage and non-blocking update/draw. Never initialize shared pins/display
   or write flash from the game module.
3. Declare factory in `src/core/game_interface.h`, append to static registry in
   `src/game_manager.cpp`. Up to `MAX_GAMES=16` save slots are available (compile
   assertion checks it). NVS `id()` must be unique and <=15 characters.
4. Add a source-filtered single-game PlatformIO environment and host tests,
   compile and physically test in isolation. Use your factory in that build.
5. Only then enable in the default registry and CI build sequence. Menu/score
   pages discover names/icons/count automatically; main loop and save policy
   need no game-specific edits. Re-measure linked size, min heap, stack and FPS.

Future incompatible display libraries should get an adapter, not a global
replacement imposed on other games. For these selected games, their original
logic was already separable from rendering; carrying three competing hardware
transports into one SPI bus was unnecessary.

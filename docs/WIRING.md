# PHASE 1 — Hardware / GPIO audit

Target: **ESP32-C3 Super Mini**, Arduino framework, 4 MB flash assumed and must be
verified on the actual board. No PSRAM required. Super Mini clones vary; compare
silkscreen, native USB wiring and regulator with your actual PCB before power-on.

## TFT (mandatory mapping)

| ST7735 / ST7735S 1.8 inch | ESP32-C3 |
|---|---|
| SCLK / SCK | GPIO **4** |
| MOSI / SDA / DIN | GPIO **5** (SPI data, not I²C SDA) |
| DC / A0 / RS | GPIO **6** |
| CS | GPIO **7** |
| RST / RES | GPIO **10** |
| VCC | **3.3 V** |
| GND | GND |
| BL / LED | **3.3 V**, only if the module has suitable LED current limiting |
| MISO / SD pins | Not connected |

`SPI.begin(4, -1, 5, 7)` is called before driver initialization. Generic C3 board
variant defaults to MOSI=6/MISO=5; using defaults would conflict with DC=6 and
would **not** match this wiring. Use hardware SPI via GPIO matrix, starting at
16 MHz. `SPIClass::begin()` in core 2.0.17 returns early if the bus was already
initialized, so the display driver's later no-argument `begin()` preserves this mapping.

Default panel: `INITR_BLACKTAB`, rotation 0, 128×160. ST7735S panel tab/offset,
RGB/BGR order and inversion vary. A successful build cannot identify the panel.
If shifted or wrong colors, check `INITR_GREENTAB`/`INITR_REDTAB` and inversion on
hardware; record the working setting. Only rotations 0/180 are exposed so the
logical playfield remains 128×160. This is not arbitrary 90-degree support.

## Five buttons

| Button | GPIO | Mode | Connection |
|---|---|---|---|
| UP | **0** | INPUT_PULLUP, LOW pressed | GPIO → switch → GND |
| DOWN | **1** | INPUT_PULLUP, LOW pressed | GPIO → switch → GND |
| LEFT | **3** | INPUT_PULLUP, LOW pressed | GPIO → switch → GND |
| RIGHT | **20** | INPUT_PULLUP, LOW pressed | GPIO → series resistor → switch → GND |
| A | **21** | INPUT_PULLUP, LOW pressed | GPIO → series resistor → switch → GND |

**Important UART0 hazard:** GPIO20/21 are UART0 RX/TX, not spare pins if an
external USB–UART bridge or UART console is active. Firmware uses native USB CDC
on 18/19 and never `Serial0`/`HardwareSerial` on 20/21. Disconnect any external
UART TX/RX wiring. **ROM boot output can still drive GPIO21 before firmware
sets INPUT_PULLUP**. Add approximately **1 kΩ series resistance** in the GPIO21
button path (recommended on GPIO20 and optionally all buttons too) to limit
contention current if A is held during reset. Firmware cannot solve this boot-time
electrical condition. Validate LOW level with the pull-up and chosen resistor.
Do not directly short an actively driven UART TX to ground.

No duplicate application pins. GPIO0/1/3 are valid digital inputs. ADC functions
are unused. Strapping pins **2, 8, 9** are untouched; board BOOT normally uses 9,
and many Super Mini boards have an LED on 8. GPIO4–7 overlap the external GPIO
JTAG mapping; do not attach an external JTAG pod there while TFT is connected.
GPIO12–17 are normally flash-related and not used. GPIO18/19 are reserved for
native USB Serial/JTAG. C3 is RISC-V/single-core: classic ESP32 Xtensa assembly,
DAC composite-video output and core-1 tasks are not assumed available.

Debounce is 25ms, non-blocking. Pause: hold **LEFT+RIGHT** together for 700ms.
Chord is one-shot until released; steering on both directions is suppressed once
the pair is debounced. A first direction may act before the second is pressed.
Do not hold A expecting pause: A is needed for game actions.

## Backlight / sound / power

- BL fixed to 3.3 V means **brightness is not PWM-controllable**. UI says N/A;
  no fabricated brightness feature. A future PWM version requires a changed
  schematic, spare suitable pin and transistor/current limit, not just a setting.
- No buzzer pin assigned: sound is N/A. No timer/audio driver installed.
- Use a protected Li-ion/LiPo battery, suitable charger and separate regulated
  power path. A charged single cell can be **4.2 V**: never connect it directly
  to a 3.3 V rail or GPIO. Verify regulator input/dropout, load sharing, peak
  current, polarity and common ground. Avoid USB/battery backfeed. This firmware
  does not implement charging, battery voltage measurement or low-voltage cutoff.
- Verify TFT module/board regulator/backlight current; do not assume the Super
  Mini's regulator or a bare LED can supply/sink arbitrary current.

## Evidence actually inspected

1. [Official Espressif ESP32-C3 GPIO restrictions](https://github.com/espressif/esp-idf/blob/master/docs/en/api-reference/peripherals/gpio/esp32c3.inc).
2. [Arduino C3 pin variant, pinned 2.0.17](https://github.com/espressif/arduino-esp32/blob/2.0.17/variants/esp32c3/pins_arduino.h)
   (RX=20, TX=21, MOSI=6, MISO=5, SCK=4, SS=7).
3. [Arduino SPI initialization, pinned 2.0.17](https://github.com/espressif/arduino-esp32/blob/2.0.17/libraries/SPI/src/SPI.cpp).
4. [Community Super Mini board and SPI/UART examples](https://github.com/sigmdel/supermini_esp32c3_sketches)
   (reference only; current examples use a newer core, no source imported).
5. [Adafruit ST7735 API at 1.10.4](https://github.com/adafruit/Adafruit-ST7735-Library/blob/1.10.4/Adafruit_ST7735.h)
   and ST77xx initialization were inspected, not inferred from repository names.

**Result:** software mapping is viable subject to the UART21 protection, module
variant and power checks above. No continuity, voltage, waveform, current or
physical boot test has been performed here. Phase 5 remains a release gate.

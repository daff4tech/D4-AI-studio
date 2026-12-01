# Build and flash

See [VALIDATION.md](VALIDATION.md) for **observed** results. Instructions below
are not a claim that your physical board/display has been tested.

## Locked baseline

| Component | Version |
|---|---|
| Arduino-ESP32 (Espressif Systems) | **2.0.17** |
| PlatformIO Core used in CI | **6.1.18** |
| PlatformIO espressif32 platform | **6.9.0** |
| PIO board profile | **esp32-c3-devkitm-1**, explicit custom GPIO mapping |
| Arduino IDE board | **ESP32C3 Dev Module** |
| Adafruit GFX Library | **1.11.11** |
| Adafruit ST7735 and ST7789 Library | **1.10.4** |
| Adafruit BusIO | **1.16.1** |

This pins an older, known Arduino 2.x baseline for reproducibility. It is not a
claim that it is the latest core. Updating to Arduino 3.x requires a fresh
source/build/hardware regression, especially SPI/USB/NVS/board settings.
No Wi-Fi/Bluetooth, filesystem, SD, PSRAM or external fonts are used by the app.

## Arduino IDE 2.x (primary user workflow)

1. Copy the repository contents to a sketch folder named **DF4TECH_POCKET**.
   Do not rename the Arena Git checkout itself; copy/export to your local sketchbook.
2. Open `DF4TECH_POCKET.ino`. Code lives under `src/`; Arduino recursively
   compiles its `.cpp` files. Public headers also live under `src/core/` so they
   survive Arduino's sketch staging. `third_party/` and `test/` are not compiled.
3. Install **esp32 by Espressif Systems 2.0.17** in Boards Manager. Official
   package index (if needed) is linked from the
   [upstream installation guide](https://github.com/espressif/arduino-esp32/blob/2.0.17/docs/source/installing.rst).
4. Install the three exact Adafruit versions above using Library Manager.
   The ST7735 package declares seesaw/SD for some examples; **this sketch needs
   neither**. Install GFX + BusIO explicitly. Unused optional example libraries
   are not hardware requirements. Do not edit any global TFT_eSPI User_Setup.
5. Board **ESP32C3 Dev Module**, CPU **160 MHz**, Flash Size **4 MB**, Flash Mode
   **DIO**, Flash Frequency **40 MHz**, Partition Scheme **Default 4MB with SPIFFS**,
   **USB CDC On Boot: Enabled**. JTAG Adapter disabled unless using native USB JTAG.
   The default partition reserves SPIFFS space but firmware never mounts/uses it.
6. Select the native USB serial port. Verify, then Upload. Firmware intentionally
   refuses compilation with USB CDC disabled because GPIO20/21 are buttons.
7. If first upload fails: hold BOOT, tap RESET, release BOOT to enter download
   mode, then upload; choose the re-enumerated port if necessary. Do not attach a
   UART adapter on the button pins. Releasing RESET may re-enumerate native USB.
8. Open Serial Monitor at **115200**. No wait-for-USB loop prevents battery boot.

The CI Arduino CLI job creates a clean sketch-only copy and compiles with the
same core/libraries/board options; it does **not** automate physical IDE uploading.
Observed clean-sketch compilation: **PASS**, run linked in VALIDATION.md.
Equivalent script: `tools/build_arduino.sh` after installing `arduino-cli` 1.6.0.
The optional CI-only `DF4_REFRESH_ARDUINO_CACHE=1` refreshes a stale mkspiffs
GitHub download redirect and verifies archive size/SHA-256 against the official
index before caching; it does not replace a tool with a stub.
It downloads the pinned core/libraries to the normal Arduino data directory;
review it before running if you share that directory with other projects.

## PlatformIO (reproducible isolated builds)

```sh
python3 -m venv .venv
. .venv/bin/activate
pip install platformio==6.1.18

# Test FIRST port independently, then subsequent ports, then integration.
pio run -e snake
pio run -e tetris
pio run -e breakout
pio run -e console

# Replace PORT with your native USB port, e.g. /dev/ttyACM0 or COM5.
pio run -e snake -t upload --upload-port PORT
pio device monitor --port PORT --baud 115200
# After individual physical acceptance:
pio run -e console -t upload --upload-port PORT
```

All four environments use the real **RISC-V ESP32-C3 toolchain**, Arduino,
custom SPI pins, and NVS. Single-game builds omit other game source directories
and show only the chosen game in the same console shell. Stable NVS keys mean
scores survive switching build variants. Brightness/sound are N/A with the
mandatory wiring; rotations 0/180 only.

`pio run -e console -t size` / standard build output reports **linked static
RAM and app flash**, not peak runtime usage. Serial diagnostics every 10s
report current/minimum heap and loop-task stack high-water mark (record raw
units for your FreeRTOS/core version). No runtime measurements are available
until the board is actually running.

## Firmware artifacts

- `.pio/build/console/firmware.bin` is the **application image**, not a merged
  whole-flash image. **Do not flash it at address 0**.
- Let PlatformIO/Arduino uploader supply the correct bootloader, partition table,
  OTA initialization data and app offsets. This is safer than guessing offsets.
- GitHub Actions workflow **Firmware validation** builds isolated games in order,
  then the console; the Arduino job separately checks sketch packaging. Artifacts
  include `.bin`, `.elf` and build logs for 14 days, not permanently versioned releases.
- Logs/artifact download may be blocked inside the Arena sandbox by external CDN
  restrictions; open the linked GitHub run in your browser. Checks annotations
  also report size/error evidence through the GitHub API.
- Generated binaries/build outputs are ignored by Git. Source and pinned build
  configuration are the persistent deliverables. A production release must
  additionally archive all actual SDK/library license notices and rebuild sources
  as described in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

## Local tests without toolchain download

Linux with g++ and ASan/UBSan:

```sh
tools/test_host.sh
```

This compiles production logic with explicit test doubles for Arduino, TFT and
Preferences. It tests state/algorithms/bounds/NVS write policy, **not** SPI signals,
ESP memory layout, NVS flash behavior, frame rate or physical gameplay.

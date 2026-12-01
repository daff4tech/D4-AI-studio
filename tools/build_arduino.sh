#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p artifacts/DF4TECH_POCKET
# A clean sketch-only copy proves headers remain available in Arduino's staging area.
cp DF4TECH_POCKET.ino artifacts/DF4TECH_POCKET/
cp -R src artifacts/DF4TECH_POCKET/
index=https://espressif.github.io/arduino-esp32/package_esp32_index.json
build() {
  arduino-cli core update-index --additional-urls "$index"
  if [[ ${DF4_REFRESH_ARDUINO_CACHE:-0} == 1 ]]; then python3 tools/warm_arduino_cache.py; fi
  arduino-cli core install esp32:esp32@2.0.17 --additional-urls "$index"
  arduino-cli lib install --no-deps 'Adafruit GFX Library@1.11.11'
  arduino-cli lib install --no-deps 'Adafruit BusIO@1.16.1'
  arduino-cli lib install --no-deps 'Adafruit ST7735 and ST7789 Library@1.10.4'
  arduino-cli compile --fqbn 'esp32:esp32:esp32c3:CDCOnBoot=cdc,FlashMode=dio,FlashFreq=40,FlashSize=4M,PartitionScheme=default' \
    --output-dir artifacts/arduino-firmware artifacts/DF4TECH_POCKET
}
# Do not call the function in `if build`; bash disables errexit for every
# command in a function invoked as an if condition.
set +e
( set -e; build ) >artifacts/arduino-build.log 2>&1
status=$?
set -e
cat artifacts/arduino-build.log
python3 - "$status" <<'PY'
import pathlib,sys
lines=pathlib.Path('artifacts/arduino-build.log').read_text().splitlines()
fail=int(sys.argv[1])!=0
text='\n'.join(lines[-65:] if fail else [l for l in lines if 'bytes' in l])
text=text.replace('%','%25').replace('\r','%0D').replace('\n','%0A')
print(f'::{"error" if fail else "notice"} title=Arduino CLI build::{text}')
PY
exit "$status"

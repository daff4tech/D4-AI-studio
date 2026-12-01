# DF4TECH Pocket Console

Firmware Arduino/C++ untuk **ESP32-C3 Super Mini + TFT ST7735/ST7735S 128×160**,
lima tombol aktif LOW, tanpa microSD/PSRAM. Fokus pada **reuse dan porting kode
open-source**, bukan menulis ulang semua game dari nol.

**Status: v0.1.0 experimental — build C3 lulus, belum diuji pada perangkat fisik.**
[Build & firmware artifacts](https://github.com/daff4tech/D4-AI-studio/actions/runs/46596228054):
PlatformIO (3 game individual + gabungan) dan clean Arduino sketch **PASS**.
Ukuran gabungan: PIO **15.828 B RAM / 268.704 B Flash**; Arduino
**16.076 B RAM / 270.526 B Flash** (RAM adalah statis, bukan peak runtime). Hasil build,
ukuran RAM/Flash dan keterbatasan pengujian dicatat di [VALIDATION](docs/VALIDATION.md).
Jangan menganggap lolos kompilasi berarti pin, panel, power dan gameplay sudah
lolos uji hardware.

## Game yang benar-benar terintegrasi

| Game | Source asli / author | Lisensi | Adaptasi utama |
|---|---|---|---|
| Snake | [vmednis/arduino-snake-game](https://github.com/vmednis/arduino-snake-game), Valters Mednis | MIT | Reuse kelas Snake/Fruit/Position; array statis, input dan renderer TFT |
| Tetris | [MhageGH/esp32_ST7735_Tetris](https://github.com/MhageGH/esp32_ST7735_Tetris), Mhage | MIT | Reuse tabel rotasi/collision/line logic; buang UDP/backbuffer, tambah timer/skor |
| Breakout | [lexus2k/ssd1306 — arkanoid8](https://github.com/lexus2k/ssd1306/tree/master/examples/games/arkanoid8), Alexey Dynda | MIT | Reuse fixed-point physics dan tiga level; adapter geometri/render/input |

Tidak ada game placeholder. Pong, Shooter, Flappy, Memory, Platformer, Racing dan
2048 **belum diintegrasikan**; alasan lisensi/teknis dan kandidat alternatif ada
di [audit riset](docs/RESEARCH.md). Atribusi lengkap, file yang digunakan dan
perubahan: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Fitur konsol

- Boot DF4TECH + loading animation non-blocking.
- PLAY / HIGH SCORES / SETTINGS / ABOUT; game selector dengan icon sederhana.
- Lima tombol dengan debounce dan event press/release.
- Pause / resume / restart / exit dan Game Over screen bersama.
- Preferences/NVS high score per game; write hanya ketika rekor berubah pada
  akhir/restart/exit run, bukan setiap frame; reset dengan konfirmasi.
- Rotasi layar 0°/180° tersimpan; brightness dan sound ditandai **N/A** karena
  BL terhubung 3.3V dan belum ada buzzer.
- Dirty-cell/partial drawing tanpa RGB framebuffer penuh; heap/stack diagnostics
  ke native USB CDC tiap 10 detik.

## Wiring penting

TFT: **SCLK=4, MOSI=5, DC=6, CS=7, RST=10**, VCC/BL=3.3V, GND bersama.
Tombol: **UP=0, DOWN=1, LEFT=3, RIGHT=20, A=21**, INPUT_PULLUP, LOW ditekan.

**GPIO20/21 adalah UART0 RX/TX.** Gunakan native USB CDC (18/19), jangan pasang
USB–UART di kedua pin tombol. Tambahkan resistor seri sekitar **1kΩ pada jalur
tombol GPIO21** untuk membatasi contention dengan output boot ROM sebelum app
berjalan. MOSI default board bukan GPIO5: firmware mengaturnya eksplisit.
Lihat [WIRING.md](docs/WIRING.md) sebelum menyambungkan power. LiPo 4.2V tidak boleh
langsung ke rail 3.3V; charger/regulator/proteksi terpisah.

## Kontrol

| Konteks | Tombol |
|---|---|
| Menu / game selector / scores | UP/DOWN navigasi; A pilih; LEFT kembali |
| Semua game | Tahan **LEFT+RIGHT 700ms** untuk pause; lalu UP/DOWN dan A |
| Snake | UP/DOWN/LEFT/RIGHT bergerak; tidak bisa langsung berbalik 180° |
| Tetris | LEFT/RIGHT geser satu langkah per tekan, DOWN tahan soft drop; A rotasi searah, UP berlawanan |
| Breakout | Tahan LEFT/RIGHT untuk paddle; tiga nyawa, tiga level (level terakhir diulang) |

Rotasi layar tidak otomatis menukar arah tombol. Skor Snake = buah dimakan
(maksimal 126); Tetris = 100/baris; Breakout = jumlah brick dihancurkan. Semua
pause/restart/exit dilakukan melalui menu, tidak perlu tombol keenam.

## Build singkat

**Arduino IDE:** buka salinan sketch bernama `DF4TECH_POCKET`, pilih ESP32C3 Dev
Module, core Espressif **2.0.17**, Flash 4MB/DIO/40MHz, USB CDC On Boot **Enabled**.
Pasang Adafruit GFX **1.11.11**, ST7735/ST7789 **1.10.4**, BusIO **1.16.1**.
Panduan lengkap: [BUILD.md](docs/BUILD.md).

**PlatformIO:**

```sh
pip install platformio==6.1.18
pio run -e snake      # game pertama, tanpa dua modul lain
pio run -e tetris
pio run -e breakout
pio run -e console
pio run -e console -t upload --upload-port PORT
```

**Host tests (bukan emulator hardware):** `tools/test_host.sh` — ASan + UBSan,
production game logic, menu/input/save policy dan repeated launches.
GitHub workflow `.github/workflows/firmware.yml` menyediakan kompilasi individual,
integrasi dan clean Arduino sketch build beserta artifacts/logs.

## Dokumentasi / tahapan

1. [Hardware audit dan wiring](docs/WIRING.md).
2. [Riset, perbandingan kandidat, lisensi, SHA dan maintenance](docs/RESEARCH.md).
3. [Arsitektur, port map dan cara menambah game](docs/ARCHITECTURE.md).
4. [Build / upload / dependency versions](docs/BUILD.md).
5. [Validation, RAM/Flash, error history dan hardware acceptance](docs/VALIDATION.md).
6. [Third-party attribution dan kewajiban distribusi](THIRD_PARTY_NOTICES.md).

Phase 5 fisik tetap **PENDING**. Menu dan integrasi setelah port pertama adalah
pekerjaan software provisional agar bisa ditinjau/build; **bukan** klaim semua
fase hardware sudah selesai. Jangan merilis sebagai handheld teruji sebelum
checklist hardware per game, NVS power-cycle dan pengukuran performa dijalankan.

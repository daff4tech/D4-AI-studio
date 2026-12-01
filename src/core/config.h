#pragma once
#include <stdint.h>
namespace df4 {
constexpr char VERSION[] = "0.1.0-experimental";
constexpr int TFT_SCLK = 4, TFT_MOSI = 5, TFT_DC = 6, TFT_CS = 7, TFT_RST = 10;
constexpr int BUTTON_PINS[] = {0, 1, 3, 20, 21};
constexpr uint32_t SPI_HZ = 16000000; // conservative starting point; validate on real wiring
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t PAUSE_HOLD_MS = 700;
constexpr unsigned MAX_GAMES = 16;
}

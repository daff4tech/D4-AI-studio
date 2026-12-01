#pragma once
#include <Adafruit_ST7735.h>
namespace df4 {
class Display {
public:
  Adafruit_ST7735 tft;
  Display();
  void begin(uint8_t rotation);
  void orientation(uint8_t rotation);
  void clear();
  void text(int x, int y, const char* str, uint16_t color=ST7735_WHITE, uint8_t size=1);
  void header(const char* name, uint32_t score);
};
}

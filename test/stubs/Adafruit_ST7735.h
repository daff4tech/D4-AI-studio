#pragma once
#include <stdint.h>
#include <assert.h>
#include <string>
#include <vector>
#include "SPI.h"
#define ST7735_BLACK 0x0000
#define ST7735_WHITE 0xFFFF
#define ST7735_RED 0xF800
#define ST7735_GREEN 0x07E0
#define ST7735_BLUE 0x001F
#define ST7735_CYAN 0x07FF
#define ST7735_MAGENTA 0xF81F
#define ST7735_YELLOW 0xFFE0
#define INITR_BLACKTAB 2
// Test double, NOT a hardware or timing simulator.
class Adafruit_ST7735 {
public:
  unsigned rects=0,clears=0;
  std::vector<std::string> texts;
  Adafruit_ST7735(SPIClass*,int,int,int) {}
  void initR(int) {}
  void setSPISpeed(uint32_t) {}
  void setTextWrap(bool) {}
  void setRotation(int) {}
  void fillScreen(uint16_t) { ++clears; }
  void setTextSize(int) {}
  void setTextColor(uint16_t,uint16_t) {}
  void setCursor(int,int) {}
  void print(const char* s) { texts.emplace_back(s); if(texts.size()>1000) texts.clear(); }
  void fillRect(int x,int y,int w,int h,uint16_t) {
    assert(x>=0 && y>=0 && x+w<=128 && y+h<=160 && w>=0 && h>=0); ++rects;
  }
  void drawRect(int x,int y,int w,int h,uint16_t c) { fillRect(x,y,w,h,c); }
  void drawRoundRect(int x,int y,int w,int h,int,uint16_t c) { fillRect(x,y,w,h,c); }
};

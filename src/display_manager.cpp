#include <SPI.h>
#include <stdio.h>
#include "core/display_manager.h"
#include "core/config.h"
namespace df4 {
Display::Display(): tft(&SPI, TFT_CS, TFT_DC, TFT_RST) {}
void Display::begin(uint8_t r) {
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.initR(INITR_BLACKTAB); // try INITR_GREENTAB/REDTAB only after panel identification
  tft.setSPISpeed(SPI_HZ); tft.setTextWrap(false); orientation(r);
}
void Display::orientation(uint8_t r) { tft.setRotation(r==2 ? 2 : 0); clear(); }
void Display::clear() { tft.fillScreen(ST7735_BLACK); }
void Display::text(int x,int y,const char* s,uint16_t c,uint8_t size) {
  tft.setTextSize(size); tft.setTextColor(c,ST7735_BLACK); tft.setCursor(x,y); tft.print(s);
}
void Display::header(const char* name,uint32_t score) {
  char buf[24]; snprintf(buf,sizeof(buf),"%s %lu",name,(unsigned long)score);
  tft.fillRect(0,0,128,16,ST7735_BLACK); text(2,3,buf,ST7735_CYAN);
}
}

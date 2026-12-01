#include <Arduino.h>
#include <esp_system.h>
#include "core/config.h"
#include "core/display_manager.h"
#include "core/input_interface.h"
#include "core/save_manager.h"
#include "core/menu_system.h"
#ifndef DF4_HOST_TEST
#if !defined(CONFIG_IDF_TARGET_ESP32C3)
#error "This firmware pin audit targets ESP32-C3 only. Select ESP32C3 Dev Module."
#endif
#if !ARDUINO_USB_CDC_ON_BOOT
#error "Enable USB CDC On Boot. UART0 pins GPIO20/21 are reserved for buttons."
#endif
#endif
static df4::Display display;
static df4::InputManager buttons;
static df4::SaveManager saves;
static df4::Console console(display,saves);
void setup() {
  Serial.begin(115200); // USB CDC only: never UART0 on GPIO20/21
  randomSeed(esp_random()); buttons.begin(); saves.begin(); display.begin(saves.rotation());
  console.begin(millis());
  Serial.printf("DF4TECH %s: NVS %s\n",df4::VERSION,saves.ok()?"OK":"ERROR");
}
void loop() {
  const uint32_t now=millis();
  console.tick(buttons.poll(now),now);
  static uint32_t lastReport=0;
  if (uint32_t(now-lastReport)>=10000) {
    lastReport=now;
    Serial.printf("heap=%u min_heap=%u stack_watermark=%u\n",(unsigned)esp_get_free_heap_size(),
      (unsigned)esp_get_minimum_free_heap_size(),(unsigned)uxTaskGetStackHighWaterMark(nullptr));
  }
  yield();
}

#include <Arduino.h>
#include "core/input_interface.h"
#include "core/config.h"
namespace df4 {
void InputManager::begin() { for (int p: BUTTON_PINS) pinMode(p, INPUT_PULLUP); }
Input InputManager::poll(uint32_t now) {
  uint8_t raw=0;
  for (unsigned i=0;i<5;++i) if (digitalRead(BUTTON_PINS[i])==LOW) raw|=1u<<i;
  return filter_.sample(raw, now);
}
}

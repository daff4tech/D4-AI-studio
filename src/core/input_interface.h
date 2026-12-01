#pragma once
#include <stdint.h>
namespace df4 {
enum class Key : uint8_t { Up, Down, Left, Right, A };
constexpr uint8_t keyBit(Key k) { return uint8_t(1u << uint8_t(k)); }
struct Input {
  uint8_t held = 0, pressed = 0, released = 0;
  bool pause = false;
  bool down(Key k) const { return held & keyBit(k); }
  bool hit(Key k) const { return pressed & keyBit(k); }
};
// Pure debounce/chord reducer: independently testable without Arduino.
class InputFilter {
  uint8_t raw_ = 0, stable_ = 0;
  uint32_t changed_[5] = {}, chordAt_ = 0;
  bool chord_ = false, fired_ = false;
public:
  Input sample(uint8_t raw, uint32_t now);
};
class InputManager {
  InputFilter filter_;
public:
  void begin();
  Input poll(uint32_t now);
};
}

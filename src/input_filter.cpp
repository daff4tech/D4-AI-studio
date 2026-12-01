#include "core/input_interface.h"
#include "core/config.h"
namespace df4 {
Input InputFilter::sample(uint8_t raw, uint32_t now) {
  Input out;
  for (unsigned n=0; n<5; ++n) {
    const uint8_t b=1u<<n;
    if ((raw ^ raw_) & b) changed_[n]=now;
    if (((raw ^ stable_) & b) && uint32_t(now-changed_[n])>=DEBOUNCE_MS) {
      stable_ ^= b;
      if (stable_ & b) out.pressed |= b; else out.released |= b;
    }
  }
  raw_=raw; out.held=stable_;
  const uint8_t combo=keyBit(Key::Left)|keyBit(Key::Right);
  if ((stable_ & combo)==combo) {
    if (!chord_) { chordAt_=now; chord_=true; }
    if (!fired_ && uint32_t(now-chordAt_)>=PAUSE_HOLD_MS) { out.pause=true; fired_=true; }
    out.held &= ~combo; out.pressed &= ~combo; // reserve chord, do not steer both ways
  } else { chord_=false; fired_=false; }
  return out;
}
}

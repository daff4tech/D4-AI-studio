// Derived from Valters Mednis, MIT (2020). Modified 2026-12-01.
// See third_party/snake/LICENSE and THIRD_PARTY_NOTICES.md.
#include "Arduino.h"
#include "position.h"

Position::Position(uint8_t x, uint8_t y) {
  this->x = x;
  this->y = y;
}

bool operator==(const Position &p1, const Position &p2) {
  return (p1.x == p2.x) && (p1.y == p2.y);
}

bool operator!=(const Position &p1, const Position &p2) {
  return !(p1 == p2);
}

// Derived from Valters Mednis, MIT (2020). Modified 2026-12-01.
// See third_party/snake/LICENSE and THIRD_PARTY_NOTICES.md.
#include "Arduino.h"
#pragma once

class Position {
  public:
    Position(uint8_t x, uint8_t y);
    uint8_t x;
    uint8_t y;
    friend bool operator==(const Position &p1, const Position &p2);
    friend bool operator!=(const Position &p1, const Position &p2);
};

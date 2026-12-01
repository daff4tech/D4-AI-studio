// Derived from Valters Mednis, MIT (2020). Modified 2026-12-01.
// See third_party/snake/LICENSE and THIRD_PARTY_NOTICES.md.
#pragma once

#include "snake.h"
#include "position.h"

class Fruit {
  public:
    Fruit(Snake * snake);
    void randomize(Snake * snake);
    const Position getPosition();
  private:
    Position position { Position(0, 0) };
};

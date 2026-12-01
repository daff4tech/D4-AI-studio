// Derived from Valters Mednis, MIT (2020). Modified 2026-12-01.
// See third_party/snake/LICENSE and THIRD_PARTY_NOTICES.md.
#pragma once
#include "Arduino.h"
#include "position.h"

enum Direction {
  UP,
  LEFT,
  DOWN,
  RIGHT
};

class Snake {
  public:
    Snake();
    void reset();
  
    Position nextHeadPosition();
    void turn(Direction direction);
    void advance();
    void grow();

    bool isAlive() const;
    uint8_t getPoints() const;
    Position getHeadPosition() const;
    const uint8_t (*getBody() const)[8];
    const static uint8_t BODY_WIDTH = 16;
    const static uint8_t BODY_HEIGHT = 8;
  private:
    bool alive = true;
    Direction direction;
    Direction turnDirection;
    Position head { Position(0, 0) };
    uint8_t bodyLength = 2;
    uint8_t body[BODY_WIDTH][BODY_HEIGHT] = {};
};

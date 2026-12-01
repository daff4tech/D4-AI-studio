#pragma once
#include <stdint.h>
#include "input_interface.h"
namespace df4 {
class Display;
class Game {
public:
  virtual ~Game() = default;
  virtual const char* name() const = 0;
  virtual const char* id() const = 0; // stable NVS key, never a menu index
  virtual void icon(Display&, int x, int y) = 0;
  virtual void init(uint32_t now) = 0;
  virtual void update(uint32_t now) = 0;
  virtual void draw(Display&, bool force=false) = 0;
  virtual void handleInput(const Input&) = 0;
  virtual void exit() = 0;
  virtual uint32_t score() const = 0;
  virtual bool over() const = 0;
};
Game& snakeGame();
Game& tetrisGame();
Game& breakoutGame();
}

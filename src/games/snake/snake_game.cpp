// Platform adapter for vmednis/arduino-snake-game (MIT), not a replacement algorithm.
#include "../../core/game_interface.h"
#include "../../core/display_manager.h"
#include "snake.h"
#include "fruit.h"
#include <string.h>
namespace df4 {
class SnakeGame final: public Game {
  Snake snake_;
  Fruit fruit_{&snake_};
  uint8_t rendered_[16][8] = {};
  uint32_t tick_=0, shown_=UINT32_MAX;
  bool won_=false;
public:
  const char* name() const override { return "Snake"; }
  const char* id() const override { return "snake"; }
  void icon(Display& d,int x,int y) override { for (int i=0;i<3;++i) d.tft.fillRect(x+i*4,y+4,3,4,ST7735_GREEN); d.tft.fillRect(x+8,y,3,4,ST7735_CYAN); }
  void init(uint32_t now) override { snake_.reset(); fruit_.randomize(&snake_); won_=false; tick_=now; shown_=UINT32_MAX; memset(rendered_,255,sizeof(rendered_)); }
  void handleInput(const Input& in) override {
    if (in.hit(Key::Up)) snake_.turn(UP);
    if (in.hit(Key::Down)) snake_.turn(DOWN);
    if (in.hit(Key::Left)) snake_.turn(LEFT);
    if (in.hit(Key::Right)) snake_.turn(RIGHT);
  }
  void update(uint32_t now) override {
    if (over() || uint32_t(now-tick_)<150) return;
    tick_=now;
    const bool eat=snake_.nextHeadPosition()==fruit_.getPosition();
    if (eat) snake_.grow();
    snake_.advance();
    if (eat && snake_.isAlive()) {
      won_=snake_.getPoints()==126;
      if (!won_) fruit_.randomize(&snake_);
    }
  }
  void draw(Display& d,bool force) override {
    if (force) memset(rendered_,255,sizeof(rendered_));
    if (force || shown_!=score()) { d.header(name(),score()); shown_=score(); }
    const auto body=snake_.getBody(); const Position fruit=fruit_.getPosition(),head=snake_.getHeadPosition();
    for (int x=0;x<16;++x) for (int y=0;y<8;++y) {
      uint8_t cell=body[x][y]?1:0;
      if (head.x==x && head.y==y) cell=2;
      if (!won_ && fruit.x==x && fruit.y==y) cell=3;
      if (rendered_[x][y]==cell) continue;
      rendered_[x][y]=cell;
      const uint16_t colors[]={ST7735_BLACK,ST7735_GREEN,ST7735_CYAN,ST7735_RED};
      d.tft.fillRect(x*8,32+y*12,8,12,ST7735_BLACK);
      if (cell) d.tft.fillRect(x*8+1,33+y*12,6,10,colors[cell]);
    }
  }
  void exit() override {}
  uint32_t score() const override { return snake_.getPoints(); }
  bool over() const override { return won_ || !snake_.isAlive(); }
};
Game& snakeGame() { static SnakeGame g; return g; }
}

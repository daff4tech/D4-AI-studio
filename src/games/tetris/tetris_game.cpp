// Port of MhageGH/esp32_ST7735_Tetris, Copyright (c) 2017 Mhage, MIT.
// Modified 2026-12-01: scheduler, GPIO input, cell rendering, safe spawn, row clearing.
// Full notice: third_party/tetris/LICENSE.txt and THIRD_PARTY_NOTICES.md.
#include <Arduino.h>
#include <string.h>
#include "../../core/game_interface.h"
#include "../../core/display_manager.h"
namespace df4 { namespace falling {
const int Width=10, Height=20;
int screen[Width][Height] = {};
struct Point {
  int X;
  int Y;
};

struct Block {
  Point square[4][4];
  int numRotate;
  int color;
};

Point pos;
Block block;
int rot;
int fall_cnt = 0;
uint32_t points = 0;
bool started = false;
bool gameover = false;

const Block blocks[7] = {
  {{{{ -1, 0}, {0, 0}, {1, 0}, {2, 0}}, {{0, -1}, {0, 0}, {0, 1}, {0, 2}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}}, 2, 1},
  {{{{0, -1}, {1, -1}, {0, 0}, {1, 0}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}}, 1, 2},
  {{{{ -1, -1}, { -1, 0}, {0, 0}, {1, 0}}, {{ -1, 1}, {0, 1}, {0, 0}, {0, -1}}, {{ -1, 0}, {0, 0}, {1, 0}, {1, 1}}, {{1, -1}, {0, -1}, {0, 0}, {0, 1}}}, 4, 3},
  {{{{ -1, 0}, {0, 0}, {0, 1}, {1, 1}}, {{0, -1}, {0, 0}, { -1, 0}, { -1, 1}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}}, 2, 4},
  {{{{ -1, 0}, {0, 0}, {1, 0}, {1, -1}}, {{ -1, -1}, {0, -1}, {0, 0}, {0, 1}}, {{ -1, 1}, { -1, 0}, {0, 0}, {1, 0}}, {{0, -1}, {0, 0}, {0, 1}, {1, 1}}}, 4, 5},
  {{{{ -1, 1}, {0, 1}, {0, 0}, {1, 0}}, {{0, -1}, {0, 0}, {1, 0}, {1, 1}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}, {{0, 0}, {0, 0}, {0, 0}, {0, 0}}}, 2, 6},
  {{{{ -1, 0}, {0, 0}, {1, 0}, {0, -1}}, {{0, -1}, {0, 0}, {0, 1}, { -1, 0}}, {{ -1, 0}, {0, 0}, {1, 0}, {0, 1}}, {{0, -1}, {0, 0}, {0, 1}, {1, 0}}}, 4, 7}
};

void PutStartPos() {
  pos.X = 4;
  pos.Y = 1;
  block = blocks[random(7)];
  rot = random(block.numRotate);
}

bool GetSquares(Block block, Point pos, int rot, Point* squares) {
  bool overlap = false;
  for (int i = 0; i < 4; ++i) {
    Point p;
    p.X = pos.X + block.square[rot][i].X;
    p.Y = pos.Y + block.square[rot][i].Y;
    overlap |= p.X < 0 || p.X >= Width || p.Y < 0 || p.Y >= Height || screen[p.X][p.Y] != 0;
    squares[i] = p;
  }
  return !overlap;
}


void DeleteLine() {
  for (int j = 0; j < Height; ++j) {
    bool Delete = true;
    for (int i = 0; i < Width; ++i) if (screen[i][j] == 0) Delete = false;
    if (Delete) {
      for (int k = j; k >= 1; --k) for (int i = 0; i < Width; ++i) screen[i][k] = screen[i][k - 1];
      for (int i = 0; i < Width; ++i) screen[i][0] = 0; // fix duplicated top row
      points += 100; // upstream had no score
    }
  }
}

void ReviseScreen(Point next_pos, int next_rot) {
  if (!started) return;
  Point next_squares[4];
  for (int i = 0; i < 4; ++i) screen[pos.X + block.square[rot][i].X][pos.Y + block.square[rot][i].Y] = 0;
  if (GetSquares(block, next_pos, next_rot, next_squares)) {
    for (int i = 0; i < 4; ++i) screen[next_squares[i].X][next_squares[i].Y] = block.color;
    pos = next_pos;
    rot = next_rot;
  }
  else {
    for (int i = 0; i < 4; ++i) screen[pos.X + block.square[rot][i].X][pos.Y + block.square[rot][i].Y] = block.color;
    if (next_pos.Y == pos.Y + 1) {
      DeleteLine();
      PutStartPos();
      if (!GetSquares(block, pos, rot, next_squares)) {
        gameover = true; // never write invalid spawn coordinates
      } else {
        for (int i = 0; i < 4; ++i) screen[next_squares[i].X][next_squares[i].Y] = block.color;
      }
    }
  }

}


} // namespace falling
class TetrisGame final: public Game {
  uint32_t tick_=0, shown_=UINT32_MAX;
  uint8_t rendered_[10][20] = {};
  Input input_;
public:
  const char* name() const override { return "Tetris"; }
  const char* id() const override { return "tetris"; }
  void icon(Display& d,int x,int y) override { for (int i=0;i<3;++i) d.tft.fillRect(x+i*4,y+4,3,4,ST7735_MAGENTA); d.tft.fillRect(x+4,y,3,4,ST7735_MAGENTA); }
  void init(uint32_t now) override {
    using namespace falling;
    memset(screen,0,sizeof(screen)); memset(rendered_,255,sizeof(rendered_));
    points=0; gameover=false; started=true; fall_cnt=0; input_={}; tick_=now; shown_=UINT32_MAX;
    PutStartPos();
    Point squares[4];
    if (GetSquares(block,pos,rot,squares)) for (auto p:squares) screen[p.X][p.Y]=block.color;
    else gameover=true;
  }
  void handleInput(const Input& in) override {
    input_.held=in.held; input_.pressed |= in.pressed;
  }
  void update(uint32_t now) override {
    using namespace falling;
    if (gameover || uint32_t(now-tick_)<50) return;
    tick_=now;
    Point next_pos=pos; int next_rot=rot;
    if ((fall_cnt=(fall_cnt+1)%10)==0 || input_.down(Key::Down)) next_pos.Y++;
    else if (input_.hit(Key::Left)) next_pos.X--;
    else if (input_.hit(Key::Right)) next_pos.X++;
    else if (input_.hit(Key::A)) next_rot=(rot+1)%block.numRotate;
    else if (input_.hit(Key::Up)) next_rot=(rot+block.numRotate-1)%block.numRotate;
    input_.pressed=0;
    ReviseScreen(next_pos,next_rot);
  }
  void draw(Display& d,bool force) override {
    using namespace falling;
    static const uint16_t colors[]={ST7735_BLACK,ST7735_CYAN,ST7735_YELLOW,ST7735_BLUE,ST7735_GREEN,0xFD20,ST7735_RED,ST7735_MAGENTA};
    if (force) { memset(rendered_,255,sizeof(rendered_)); d.tft.drawRect(32,19,62,122,ST7735_WHITE); }
    if (force || shown_!=points) { d.header(name(),points); shown_=points; }
    for (int x=0;x<Width;++x) for (int y=0;y<Height;++y) {
      if (rendered_[x][y]==screen[x][y]) continue;
      rendered_[x][y]=screen[x][y];
      d.tft.fillRect(33+x*6,20+y*6,6,6,colors[screen[x][y]]);
      if (screen[x][y]) d.tft.drawRect(33+x*6,20+y*6,6,6,ST7735_BLACK);
    }
  }
  void exit() override { input_={}; }
  uint32_t score() const override { return falling::points; }
  bool over() const override { return falling::gameover; }
};
Game& tetrisGame() { static TetrisGame g; return g; }
}

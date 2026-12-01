// Port of lexus2k/ssd1306 examples/games/arkanoid8, MIT.
// Copyright (c) 2018, Alexey Dynda. Modified 2026-12-01.
// Rendering/engine removed; fixed final-level bounds and bounded collision retries.
// Full notice: third_party/breakout/LICENSE and THIRD_PARTY_NOTICES.md.
#include <Arduino.h>
#include <string.h>
#include "../../core/game_interface.h"
#include "../../core/display_manager.h"
namespace df4 { namespace bricks {
// Small adapter for only the NanoPoint/NanoRect operations used by upstream physics.
struct NanoPoint {
  int x,y;
  constexpr NanoPoint(int a=0,int b=0):x(a),y(b) {}
  void setPoint(int a,int b) { x=a; y=b; }
  NanoPoint operator-(NanoPoint b) const { return {x-b.x,y-b.y}; }
  NanoPoint operator>>(int n) const { return {x>>n,y>>n}; }
  NanoPoint operator<<(int n) const { return {x*(1<<n),y*(1<<n)}; }
  NanoPoint& operator+=(NanoPoint b) { x+=b.x; y+=b.y; return *this; }
};
struct NanoRect {
  NanoPoint p1,p2;
  int width() const { return p2.x-p1.x+1; }
  int height() const { return p2.y-p1.y+1; }
  bool collisionX(int x) const { return x>=p1.x && x<=p2.x; }
  bool above(NanoPoint p) const { return p.y<p1.y; }
  bool below(NanoPoint p) const { return p.y>p2.y; }
  bool collision(NanoPoint p) const { return collisionX(p.x) && !above(p) && !below(p); }
  void move(int x,int y) { p1+={x,y}; p2+={x,y}; }
  void setRect(int x1,int y1,int x2,int y2) { p1={x1,y1}; p2={x2,y2}; }
};
constexpr int MAX_LEVELS=3, BLOCK_NUM_ROWS=5, BLOCKS_PER_ROW=8, MAX_BLOCKS_PER_ROW=8, PIX_BITS=2;
static uint8_t g_level=0, lives=3;
static uint32_t g_score=0;
static bool ended=false;
static Input controls;
static const NanoRect gameArea={{0,0},{63,63}};
static const NanoRect blockArea={{0,8},{BLOCKS_PER_ROW*8-1,8+BLOCK_NUM_ROWS*4-1}};
struct {
  struct {
    NanoRect platform;
    NanoPoint ball,ballScaled,ballSpeed;
    uint8_t blocks[BLOCK_NUM_ROWS][MAX_BLOCKS_PER_ROW];
    uint8_t blocksLeft,frames;
  } battleField;
} gameState;
void startBattleField(bool reload);
const uint8_t levels[MAX_LEVELS][BLOCK_NUM_ROWS][MAX_BLOCKS_PER_ROW] =
{
    {   // LEVEL 1
        { 1,1,1,1,1,1,1,1, },
        { 2,2,2,2,2,2,2,2, },
        { 3,3,3,3,3,3,3,3, },
        { 4,4,4,4,4,4,4,4, },
        { 5,5,5,5,5,5,5,5, },
    },
    {   // LEVEL 2
        { 7,8,0,0,0,0,0,0, },
        { 7,8,9,6,0,0,0,0, },
        { 7,8,9,6,1,4,0,0, },
        { 7,8,9,6,1,4,5,3, },
        { 1,1,1,1,1,1,1,2, },
    },
    {   // LEVEL 3
        { 0,0,1,1,1,1,0,0, },
        { 0,1,2,1,1,2,1,0, },
        { 1,1,1,1,1,1,1,1, },
        { 1,0,1,1,1,1,0,1, },
        { 0,0,1,0,0,1,0,0, },
    },
};


/* Moves platform right or left according to pressed keys */
void movePlatform(void)
{
    if (controls.down(Key::Left) && gameState.battleField.platform.p1.x > 0)
    {
        gameState.battleField.platform.move(-1, 0);
    }
    if (controls.down(Key::Right) && gameState.battleField.platform.p2.x < gameArea.width()-1)
    {
        gameState.battleField.platform.move(+1, 0);
    }
}

bool checkBlockHit(void)
{
    if (!blockArea.collision(gameState.battleField.ball))
    {
        return false;
    }
    NanoPoint p = gameState.battleField.ball - blockArea.p1;
    uint8_t row = p.y >> 2;
    uint8_t column = p.x >> 3;
    if (!gameState.battleField.blocks[row][column])
    {
        return false;
    }
    gameState.battleField.blocks[row][column] = 0;
    gameState.battleField.blocksLeft--;
    g_score++;
    if (((p.y & 3) == 2) || (p.y & 3) == 1)
    {
        gameState.battleField.ballSpeed.x = -gameState.battleField.ballSpeed.x;
    }
    else
    {
        gameState.battleField.ballSpeed.y = -gameState.battleField.ballSpeed.y;
    }
    return true;
}

bool checkPlatformHit()
{
    if (gameState.battleField.ballSpeed.y > 0 && gameState.battleField.platform.collisionX( gameState.battleField.ball.x ) &&
        !gameState.battleField.platform.above( gameState.battleField.ball ) &&
        !gameState.battleField.platform.below( gameState.battleField.ball ) )
    {
        if (gameState.battleField.ball.x < gameState.battleField.platform.p1.x + 3)
        {
            gameState.battleField.ballSpeed.x = -3;
            gameState.battleField.ballSpeed.y = -gameState.battleField.ballSpeed.y;
        }
        else if (gameState.battleField.ball.x > gameState.battleField.platform.p2.x - 3)
        {
            gameState.battleField.ballSpeed.x = +3;
            gameState.battleField.ballSpeed.y = -gameState.battleField.ballSpeed.y;
        }
        else
        {
            gameState.battleField.ballSpeed.x = gameState.battleField.ballSpeed.x > 0 ? 2: -2;
            gameState.battleField.ballSpeed.y = -gameState.battleField.ballSpeed.y;
        }
        return true;
    }
    return false;
}

bool checkGameAreaHit(void)
{
    bool hit = false;
    if ((gameState.battleField.ball.x < 0) ||
        (gameState.battleField.ball.x >= gameArea.width()))
    {
        hit = true;
        gameState.battleField.ballSpeed.x = -gameState.battleField.ballSpeed.x;
    }
    if ((gameState.battleField.ball.y < 0) ||
        (gameState.battleField.ball.y >= gameArea.height()))
    {
        hit = true;
        gameState.battleField.ballSpeed.y = -gameState.battleField.ballSpeed.y;
        if (gameState.battleField.ball.y >= gameArea.height())
        {
             if (--lives == 0) { ended=true; return false; }
             startBattleField( false );
        }
    }
    return hit;
}

void moveBall(void)
{
    bool moveBall;
    uint8_t iterations=0;
    do
    {
        gameState.battleField.ballScaled += gameState.battleField.ballSpeed;
        gameState.battleField.ball = gameState.battleField.ballScaled >> PIX_BITS;
        moveBall = false;
        if (checkGameAreaHit())
        {
            moveBall = true;
        }
        if (checkPlatformHit())
        {
            moveBall = true;
        }
        if (checkBlockHit())
        {
            moveBall = true;
        }
    }
    while (moveBall && !ended && ++iterations < 8); // bound upstream collision retry loop
}

void battleFieldLoop(void)
{
    movePlatform();
    moveBall();
    /* Refresh debug information if we need it */
    gameState.battleField.frames++;
    if (gameState.battleField.blocksLeft == 0)
    {
        g_level++;
        startBattleField( true );
    }
}

void loadLevel(void)
{
    /* Loading level */
    if (g_level >= MAX_LEVELS)
    {
       g_level = MAX_LEVELS-1;
    }
    gameState.battleField.blocksLeft = 0;
    for (uint8_t i =0; i<BLOCKS_PER_ROW; i++)
    {
        for (uint8_t j=0; j<BLOCK_NUM_ROWS; j++)
        {
            uint8_t block = levels[g_level][j][i];
            gameState.battleField.blocks[j][i] = block;
            if (block)
            {
                gameState.battleField.blocksLeft++;
            }
        }
    }
    gameState.battleField.frames = 0;
}

void startBattleField(bool reload)
{
    gameState.battleField.platform.setRect( 4, 56, 15, 58 );
    gameState.battleField.ball.setPoint( 9, 55);
    gameState.battleField.ballScaled = gameState.battleField.ball << PIX_BITS;
    gameState.battleField.ballSpeed.setPoint( 3, -(1<<PIX_BITS) );
    if ( reload )
    {
        loadLevel();
    }

    /* Show level info in popup message */

}

} // namespace bricks
class BreakoutGame final: public Game {
  uint32_t tick_=0, shown_=UINT32_MAX;
  uint8_t rendered_[5][8] = {};
  int oldBallX_=0,oldBallY_=0,oldPaddleX_=0;
  uint8_t shownLives_=0, shownLevel_=255;
public:
  const char* name() const override { return "Breakout"; }
  const char* id() const override { return "breakout"; }
  void icon(Display& d,int x,int y) override { for (int i=0;i<3;++i) d.tft.fillRect(x+i*4,y,3,3,ST7735_YELLOW); d.tft.fillRect(x+2,y+8,8,2,ST7735_CYAN); }
  void init(uint32_t now) override {
    using namespace bricks;
    g_level=0; g_score=0; lives=3; ended=false; controls={}; tick_=now;
    shown_=UINT32_MAX; shownLives_=0; shownLevel_=255; memset(rendered_,255,sizeof(rendered_)); startBattleField(true);
  }
  void handleInput(const Input& in) override { bricks::controls=in; }
  void update(uint32_t now) override {
    if (bricks::ended || uint32_t(now-tick_)<22) return;
    tick_=now; bricks::battleFieldLoop();
  }
  void draw(Display& d,bool force) override {
    using namespace bricks;
    auto& f=gameState.battleField;
    static const uint16_t colors[]={0,0x8410,ST7735_RED,ST7735_YELLOW,ST7735_BLUE,ST7735_MAGENTA,ST7735_GREEN,ST7735_WHITE,0xFD20,ST7735_CYAN};
    if (force) memset(rendered_,255,sizeof(rendered_));
    if (force || shown_!=g_score) { d.header(name(),g_score); shown_=g_score; }
    if (force || shownLives_!=lives || shownLevel_!=g_level) {
      char buf[24]; snprintf(buf,sizeof(buf),"Lives %u  Level %u",lives,g_level+1);
      d.text(2,151,buf); shownLives_=lives; shownLevel_=g_level;
    }
    // Erase only moving objects; redraw any brick intersected by their old rectangle.
    if (!force) {
      d.tft.fillRect(oldBallX_*2,20+oldBallY_*2,2,2,ST7735_BLACK);
      d.tft.fillRect(oldPaddleX_*2,132,24,6,ST7735_BLACK);
      if (oldBallX_>=0 && oldBallX_<64 && oldBallY_>=8 && oldBallY_<28) rendered_[(oldBallY_-8)/4][oldBallX_/8]=255;
    }
    for (int y=0;y<5;++y) for (int x=0;x<8;++x) {
      uint8_t c=f.blocks[y][x]; if (rendered_[y][x]==c) continue; rendered_[y][x]=c;
      d.tft.fillRect(x*16,36+y*8,16,8,ST7735_BLACK);
      if (c) d.tft.fillRect(x*16+1,37+y*8,14,6,colors[c]);
    }
    d.tft.fillRect(f.platform.p1.x*2,132,24,6,ST7735_CYAN);
    d.tft.fillRect(f.ball.x*2,20+f.ball.y*2,2,2,ST7735_WHITE);
    oldBallX_=f.ball.x; oldBallY_=f.ball.y; oldPaddleX_=f.platform.p1.x;
  }
  void exit() override { bricks::controls={}; }
  uint32_t score() const override { return bricks::g_score; }
  bool over() const override { return bricks::ended; }
};
Game& breakoutGame() { static BreakoutGame g; return g; }
}

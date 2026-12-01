#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <Arduino.h>
#include "../src/core/config.h"
#include "../src/core/game_manager.h"
#include "../src/core/menu_system.h"
#include "../src/games/snake/snake.h"
#include "../src/games/snake/fruit.h"
// Include port units here so edge cases exercise the actual production physics,
// not a reimplementation. They must not ALSO be compiled separately for this test.
#include "../src/games/tetris/tetris_game.cpp"
#include "../src/games/breakout/breakout_game.cpp"
using namespace df4;
static Input key(Key k) { Input i; i.held=i.pressed=keyBit(k); return i; }
static void testInput() {
  InputFilter f;
  assert(!f.sample(keyBit(Key::A),0).pressed);
  assert(!f.sample(0,10).pressed); // bounce
  assert(!f.sample(keyBit(Key::A),20).pressed);
  assert(f.sample(keyBit(Key::A),45).hit(Key::A));
  assert(!f.sample(keyBit(Key::A),200).pressed);
  f.sample(0,201); assert(f.sample(0,226).released==keyBit(Key::A));
  const auto chord=keyBit(Key::Left)|keyBit(Key::Right);
  f.sample(chord,300); assert(!f.sample(chord,325).pause);
  assert(!f.sample(chord,1024).pause); assert(f.sample(chord,1025).pause);
  assert(!f.sample(chord,2000).pause); // one-shot
  f.sample(0,2001); f.sample(0,2026);
  f.sample(chord,2100); f.sample(chord,2125); assert(f.sample(chord,2825).pause);
  InputFilter wrap;
  wrap.sample(keyBit(Key::Up),UINT32_MAX-10); assert(wrap.sample(keyBit(Key::Up),20).hit(Key::Up));
  for (unsigned a=0;a<10;++a) for (unsigned b=a+1;b<10;++b) {
    const int pins[]={TFT_SCLK,TFT_MOSI,TFT_DC,TFT_CS,TFT_RST,0,1,3,20,21}; assert(pins[a]!=pins[b]);
  }
}
static void testSnake() {
  Snake s; assert(s.getPoints()==0 && s.isAlive());
  auto p=s.getHeadPosition(); s.turn(LEFT); s.advance(); assert(s.getHeadPosition().x==p.x+1); // no reversal
  s.reset(); s.turn(UP); s.turn(LEFT); s.advance(); // repeated input cannot reverse committed heading
  assert(s.getHeadPosition().y==3);
  s.reset(); s.grow(); s.advance(); assert(s.getPoints()==1);
  s.reset(); for(int i=0;i<30;++i) s.advance(); assert(!s.isAlive());
  s.reset(); Fruit fruit(&s); for(int n=0;n<1000;++n) { fruit.randomize(&s); auto f=fruit.getPosition(); assert(f.x<16 && f.y<8 && s.getBody()[f.x][f.y]==0); }
  for(int n=0;n<500;++n) { s.grow(); } assert(s.getPoints()==126); // saturates at board capacity
}
static void testTetris() {
  using namespace falling;
  auto& g=tetrisGame(); g.init(0);
  Point sq[4];
  for(int b=0;b<7;++b) for(int r=0;r<blocks[b].numRotate;++r) {
    memset(screen,0,sizeof(screen)); assert(!GetSquares(blocks[b],{-20,-20},r,sq));
    assert(!GetSquares(blocks[b],{20,20},r,sq)); assert(GetSquares(blocks[b],{4,4},r,sq));
  }
  memset(screen,0,sizeof(screen)); points=0;
  for(int x=0;x<10;++x) screen[x][0]=screen[x][18]=screen[x][19]=1;
  screen[3][17]=2; DeleteLine(); assert(points==300);
  for(int x=0;x<10;++x) assert(screen[x][0]==0);
  assert(screen[3][19]==2);
  // Invalid spawn: previously wrote over occupied cells / unsafe coordinates.
  g.init(0); memset(screen,0,sizeof(screen));
  for(int x=3;x<=6;++x) for(int y=0;y<4;++y) screen[x][y]=1;
  pos={4,19}; block=blocks[1]; rot=0;
  for(auto p: block.square[0]) screen[pos.X+p.X][pos.Y+p.Y]=block.color;
  ReviseScreen({4,20},0); assert(gameover); // floor lock, then occupied spawn
  g.init(UINT32_MAX-10); g.update(50); // millis wrap
}
static void testBreakout() {
  using namespace bricks;
  auto& g=breakoutGame(); g.init(0);
  for(int l=0;l<8;++l) { g_level=l; loadLevel(); assert(g_level<MAX_LEVELS && gameState.battleField.blocksLeft>0); }
  auto& f=gameState.battleField;
  f.ball={16,8}; f.ballSpeed={3,-4}; const auto score=g_score; assert(checkBlockHit()); assert(g_score==score+1); assert(!checkBlockHit());
  g.init(0);
  for(int n=0;n<3;++n) { f.ball={60,64}; checkGameAreaHit(); }
  assert(g.over() && lives==0);
  g.init(0); f.ball={f.platform.p1.x,56}; f.ballSpeed={2,-4}; assert(!checkPlatformHit());
  f.ballSpeed.y=4; assert(checkPlatformHit() && f.ballSpeed.y<0);
}
static void testSaves() {
  Preferences::data.clear(); Preferences::writes=0; Preferences::fail=false;
  SaveManager s; assert(s.begin()); assert(s.rotation()==0);
  assert(s.record(0,5)); assert(s.record(0,4)); assert(s.record(0,5)); assert(Preferences::writes==1);
  for(int i=0;i<10000;++i) { s.record(0,5); } assert(Preferences::writes==1);
  SaveManager reboot; assert(reboot.begin() && reboot.high(0)==5);
  assert(reboot.setRotation(2)); assert(reboot.setRotation(2)); assert(!reboot.setRotation(1)); assert(Preferences::writes==2);
  assert(reboot.resetScores()); assert(Preferences::writes==3); assert(reboot.resetScores()); assert(Preferences::writes==3);
  Preferences::fail=true; assert(!reboot.record(1,9)); assert(!reboot.ok()); assert(!reboot.record(1,10));
  Preferences::fail=false; Preferences::data["rotation"]=99; SaveManager corrupt; assert(corrupt.begin() && corrupt.rotation()==0);
}
static void testMenu() {
  Preferences::data.clear(); Preferences::writes=0; Preferences::fail=false;
  Display d; SaveManager s; s.begin(); d.begin(0); Console c(d,s);
  c.begin(0); c.tick({},100); assert(c.screen()==Screen::Boot);
  c.tick({},1500); assert(c.screen()==Screen::Main);
  c.tick(key(Key::A),1540); assert(c.screen()==Screen::Select);
  c.tick(key(Key::A),1580); assert(c.screen()==Screen::Playing);
  Input pause; pause.pause=true; c.tick(pause,1620); assert(c.screen()==Screen::Paused);
  c.tick(key(Key::A),1660); assert(c.screen()==Screen::Playing);
  c.tick(pause,1700); c.tick(key(Key::Down),1740); c.tick(key(Key::A),1780); assert(c.screen()==Screen::Playing); // restart
  c.tick(pause,1820); c.tick(key(Key::Down),1860); c.tick(key(Key::Down),1900); c.tick(key(Key::A),1940); assert(c.screen()==Screen::Select);
  c.tick(key(Key::Left),1980); c.tick(key(Key::Down),2020); c.tick(key(Key::Down),2060); c.tick(key(Key::A),2100); assert(c.screen()==Screen::Settings);
  for(int n=0;n<3;++n)c.tick(key(Key::Down),2140+n*40);
  c.tick(key(Key::A),2300); assert(c.screen()==Screen::ConfirmReset);
  c.tick(key(Key::A),2340); assert(c.screen()==Screen::Settings); // cancel is default
  assert(Preferences::writes==0);
}
static void soak() {
  Display d; d.begin(0); unsigned long steps=0;
  for(size_t n=0;n<gameCount();++n) {
    Game& g=gameAt(n);
    for(unsigned round=0;round<100;++round) {
      g.init(0); d.clear(); g.draw(d,true);
      for(uint32_t now=1;now<30000 && !g.over();now+=11) {
        Input in; if(random(7)==0) in=key(Key(random(5)));
        g.handleInput(in); g.update(now); if(now%3==0)g.draw(d); ++steps;
      }
      g.exit();
    }
    printf("PASS soak: %s (100 launches)\n",g.name());
  }
  printf("PASS soak total: %lu update iterations; bounds-checked draw calls\n",steps);
}
int main() {
  testInput(); puts("PASS input: debounce, edge, chord, wrap, pin uniqueness");
  testSnake(); puts("PASS Snake: turns, bounds, reset, fruit, growth");
  testTetris(); puts("PASS Tetris: shapes, bounds, clear, lock, wrap");
  testBreakout(); puts("PASS Breakout: levels, hits, lives, paddle");
  testSaves(); puts("PASS save: changed-only writes, reboot, reset, errors");
  testMenu(); puts("PASS menu: launch, pause, resume, restart, exit, reset cancel");
  soak();
}

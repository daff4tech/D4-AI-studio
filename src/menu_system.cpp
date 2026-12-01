#include <stdio.h>
#include "core/menu_system.h"
#include "core/game_manager.h"
#include "core/config.h"
namespace df4 {
void Console::go(Screen s) { screen_=s; selected_=0; dirty_=true; }
void Console::begin(uint32_t now) { bootAt_=now; frameAt_=now; go(Screen::Boot); }
void Console::launch(uint32_t now) {
  active_=selected_; gameAt(active_).init(now); go(Screen::Playing);
}
void Console::finish() {
  saves_.record(active_,gameAt(active_).score()); gameAt(active_).exit();
}
void Console::tick(const Input& in,uint32_t now) {
  if (screen_==Screen::Boot) {
    if (uint32_t(now-bootAt_)>=1500) go(Screen::Main);
  } else if (screen_==Screen::Playing) {
    if (in.pause) go(Screen::Paused);
    else {
      Game& g=gameAt(active_); g.handleInput(in); g.update(now);
      if (g.over()) { finish(); go(Screen::GameOver); }
    }
  } else {
    size_t count=0;
    switch(screen_) {
      case Screen::Main: count=4; break;
      case Screen::Select: case Screen::Scores: count=gameCount(); break;
      case Screen::Settings: count=4; break;
      case Screen::Paused: count=3; break;
      case Screen::GameOver: count=2; break;
      case Screen::ConfirmReset: count=2; break;
      default: break;
    }
    if (count && in.hit(Key::Up)) { selected_=(selected_+count-1)%count; dirty_=true; }
    if (count && in.hit(Key::Down)) { selected_=(selected_+1)%count; dirty_=true; }
    if (in.hit(Key::Left) && screen_!=Screen::Paused && screen_!=Screen::GameOver) go(Screen::Main);
    else if (in.hit(Key::A)) {
      switch(screen_) {
        case Screen::Main: {
          const Screen dest[]={Screen::Select,Screen::Scores,Screen::Settings,Screen::About};
          go(dest[selected_]); break;
        }
        case Screen::Select: launch(now); break;
        case Screen::Settings:
          if (selected_==0) { saves_.setRotation(saves_.rotation()==0?2:0); d_.orientation(saves_.rotation()); dirty_=true; }
          else if (selected_==3) go(Screen::ConfirmReset);
          break; // brightness and sound are explicitly unavailable on this wiring
        case Screen::Paused:
          if (selected_==0) go(Screen::Playing);
          else if (selected_==1) { finish(); gameAt(active_).init(now); go(Screen::Playing); }
          else { finish(); go(Screen::Select); }
          break;
        case Screen::GameOver:
          if (selected_==0) { gameAt(active_).init(now); go(Screen::Playing); }
          else go(Screen::Select);
          break;
        case Screen::ConfirmReset:
          if (selected_==1) saves_.resetScores();
          go(Screen::Settings); break;
        case Screen::About: case Screen::Scores: go(Screen::Main); break;
        default: break;
      }
    }
  }
  if (uint32_t(now-frameAt_)>=33) { frameAt_=now; render(now); }
}
void Console::render(uint32_t now) {
  if (screen_==Screen::Playing) {
    if (dirty_) d_.clear();
    gameAt(active_).draw(d_,dirty_); dirty_=false; return;
  }
  if (screen_==Screen::Boot) {
    if (dirty_) {
      d_.clear(); d_.tft.drawRoundRect(14,20,100,64,8,ST7735_CYAN);
      d_.text(22,38,"DF4TECH",ST7735_CYAN,2);
      d_.text(22,96,"POCKET CONSOLE"); dirty_=false;
    }
    unsigned progress=uint32_t(now-bootAt_)*100/1500;
    if (progress>100) progress=100;
    d_.tft.drawRect(13,121,102,9,ST7735_WHITE);
    d_.tft.fillRect(14,122,progress,7,ST7735_CYAN); return;
  }
  if (!dirty_) return;
  dirty_=false; d_.clear();
  const char* title="DF4TECH";
  const char* lines[5]={}; size_t count=0; int startY=36;
  switch(screen_) {
    case Screen::Main:
      title="POCKET CONSOLE"; lines[0]="PLAY"; lines[1]="HIGH SCORES"; lines[2]="SETTINGS"; lines[3]="ABOUT"; count=4; break;
    case Screen::Select:
      title="SELECT GAME";
      for (size_t i=(selected_/5)*5;i<gameCount() && i<(selected_/5)*5+5;++i) {
        const int y=32+(i%5)*21;
        if (i==selected_) d_.tft.drawRect(0,y-4,128,19,ST7735_CYAN);
        gameAt(i).icon(d_,8,y); d_.text(30,y,gameAt(i).name(),i==selected_?ST7735_YELLOW:ST7735_WHITE);
      }
      break;
    case Screen::Settings:
      title="SETTINGS";
      lines[0]=saves_.rotation()==0?"Orientation: 0":"Orientation: 180";
      lines[1]="Brightness: N/A"; lines[2]="Sound: N/A"; lines[3]="Reset scores"; count=4; break;
    case Screen::Paused:
      title="PAUSED"; lines[0]="Resume"; lines[1]="Restart"; lines[2]="Exit to games"; count=3; break;
    case Screen::GameOver: {
      title="GAME OVER"; char score[24]; snprintf(score,sizeof(score),"Score %lu",(unsigned long)gameAt(active_).score());
      d_.text(8,30,score,ST7735_YELLOW); lines[0]="Restart"; lines[1]="Exit to games"; count=2; startY=56; break;
    }
    case Screen::ConfirmReset:
      title="RESET ALL SCORES?"; lines[0]="Cancel"; lines[1]="Yes, reset"; count=2; break;
    case Screen::Scores:
      title="HIGH SCORES";
      for (size_t i=(selected_/5)*5;i<gameCount() && i<(selected_/5)*5+5;++i) {
        char line[32]; snprintf(line,sizeof(line),"%s: %lu",gameAt(i).name(),(unsigned long)saves_.high(i));
        d_.text(4,32+(i%5)*21,line,i==selected_?ST7735_YELLOW:ST7735_WHITE);
      }
      break;
    case Screen::About:
      title="DF4TECH";
      d_.text(2,26,"POCKET CONSOLE"); d_.text(2,40,VERSION);
      d_.text(2,60,"Snake: V. Mednis"); d_.text(2,74,"Tetris: Mhage"); d_.text(2,88,"Bricks: A. Dynda");
      d_.text(2,106,"Games: MIT license"); d_.text(2,120,"See source notices"); break;
    default: break;
  }
  d_.text(2,5,title,ST7735_CYAN);
  for (size_t i=0;i<count;++i) {
    const int y=startY+i*22;
    if (selected_==i) d_.tft.drawRect(0,y-4,128,19,ST7735_CYAN);
    d_.text(8,y,lines[i],selected_==i?ST7735_YELLOW:ST7735_WHITE);
  }
  d_.text(2,142,saves_.ok()?"A: OK  LEFT: back":"NVS ERROR: no save",saves_.ok()?ST7735_WHITE:ST7735_RED);
}
}

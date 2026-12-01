#pragma once
#include "display_manager.h"
#include "input_interface.h"
#include "save_manager.h"
namespace df4 {
enum class Screen { Boot, Main, Select, Scores, Settings, About, Playing, Paused, GameOver, ConfirmReset };
class Console {
  Display& d_;
  SaveManager& saves_;
  Screen screen_=Screen::Boot;
  size_t selected_=0, active_=0;
  uint32_t bootAt_=0, frameAt_=0;
  bool dirty_=true;
  void go(Screen s);
  void launch(uint32_t now);
  void finish();
  void render(uint32_t now);
public:
  Console(Display& d,SaveManager& s):d_(d),saves_(s) {}
  void begin(uint32_t now);
  void tick(const Input& in,uint32_t now);
  Screen screen() const { return screen_; }
};
}

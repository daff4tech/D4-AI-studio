#pragma once
#include <Preferences.h>
#include <stdint.h>
#include <stddef.h>
#include "config.h"
namespace df4 {
class SaveManager {
  Preferences nvs_;
  uint32_t scores_[GAME_COUNT]={};
  uint8_t rotation_=0;
  bool ok_=false;
public:
  bool begin();
  bool ok() const { return ok_; }
  uint8_t rotation() const { return rotation_; }
  uint32_t high(size_t i) const { return i<GAME_COUNT ? scores_[i] : 0; }
  bool record(size_t i,uint32_t score);
  bool setRotation(uint8_t r);
  bool resetScores();
};
}

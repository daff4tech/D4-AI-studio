#include "core/save_manager.h"
#include "core/game_manager.h"
namespace df4 {
bool SaveManager::begin() {
  ok_=nvs_.begin("df4pocket",false);
  if (!ok_) return false;
  rotation_=nvs_.getUChar("rotation",0);
  if (rotation_!=0 && rotation_!=2) rotation_=0;
  for (size_t i=0;i<gameCount();++i) scores_[i]=nvs_.getUInt(gameAt(i).id(),0);
  return true;
}
bool SaveManager::record(size_t i,uint32_t score) {
  if (!ok_ || i>=gameCount()) return false;
  if (score<=scores_[i]) return true;
  ok_=nvs_.putUInt(gameAt(i).id(),score)==sizeof(uint32_t);
  if (ok_) scores_[i]=score;
  return ok_;
}
bool SaveManager::setRotation(uint8_t r) {
  if (!ok_ || (r!=0 && r!=2)) return false;
  if (r==rotation_) return true;
  ok_=nvs_.putUChar("rotation",r)==sizeof(uint8_t);
  if (ok_) rotation_=r;
  return ok_;
}
bool SaveManager::resetScores() {
  if (!ok_) return false;
  for (size_t i=0;i<gameCount();++i) {
    // No write for already zero values. Individual NVS keys are power-loss safe;
    // a power loss during this multi-key reset can leave a partial reset.
    if (scores_[i] && nvs_.putUInt(gameAt(i).id(),0)!=sizeof(uint32_t)) { ok_=false; return false; }
    scores_[i]=0;
  }
  return true;
}
}

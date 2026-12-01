#include "core/game_manager.h"
namespace df4 {
using Factory=Game& (*)();
static const Factory games[]={
#if !defined(DF4_SINGLE_GAME) || DF4_SINGLE_GAME == 0
  snakeGame,
#endif
#if !defined(DF4_SINGLE_GAME) || DF4_SINGLE_GAME == 1
  tetrisGame,
#endif
#if !defined(DF4_SINGLE_GAME) || DF4_SINGLE_GAME == 2
  breakoutGame,
#endif
};
size_t gameCount() { return sizeof(games)/sizeof(games[0]); }
Game& gameAt(size_t index) { return games[index < gameCount() ? index : 0](); }
}

#include "core/game_manager.h"
#include "core/config.h"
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
static_assert(sizeof(games)/sizeof(games[0])<=MAX_GAMES,"Increase save capacity before adding more games");
size_t gameCount() { return sizeof(games)/sizeof(games[0]); }
Game& gameAt(size_t index) { return games[index < gameCount() ? index : 0](); }
}

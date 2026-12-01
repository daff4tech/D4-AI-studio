#pragma once
#include <stddef.h>
#include "game_interface.h"
namespace df4 {
size_t gameCount();
Game& gameAt(size_t index);
}

#pragma once
#include <vector>
#include <mutex>
#include "game/player.hpp"

namespace data {
    void update();
    extern std::vector<PlayerData> players;
    extern std::mutex players_mutex;
}

#pragma once
#include "world/Types.hpp"
#include <vector>

namespace pistachio {
class Physics;
class CombatPort;
class Player;
// Give each actor access to the current step, terrain, combat system and player.
struct UpdateContext {
    float dt;
    const Physics& physics;
    const std::vector<Rect>& platforms;
    CombatPort& combat;
    Player& player;
    const std::vector<Rect>* ledges{};
};
}

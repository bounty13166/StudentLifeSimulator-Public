#include "world/Loot.hpp"
#include "actors/Items.hpp"

namespace pistachio {
// Roll a drop count and scatter collectible nuts from the reward position.
std::vector<std::unique_ptr<Pickup>> Loot::drop(Vec origin, std::mt19937& random) const {
    std::vector<std::unique_ptr<Pickup>> loot;
    const int count = std::uniform_int_distribution<int>(minimum_, maximum_)(random);
    loot.reserve(count);
    for (int i = 0; i < count; ++i) {
        const float spread = count == 1 ? 0.f : (2.f * i / (count - 1) - 1.f);
        const float upward = std::uniform_real_distribution<float>(130.f, 285.f)(random);
        loot.push_back(std::make_unique<PistachioPickup>(origin - Vec{13, 26}, Vec{spread * 214, -upward}));
    }
    return loot;
}
}

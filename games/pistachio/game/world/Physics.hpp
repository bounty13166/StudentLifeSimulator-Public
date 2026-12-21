#pragma once
#include "graphics/Art.hpp"
#include <vector>
#include "world/Types.hpp"

// TileMap

namespace pistachio {
// Keep solid platforms, one-way ledges and hazards in separate collections.
class TileMap {
public:
    // Register a rectangle that blocks travel from all sides.
    void addSolid(Rect area) { solids_.push_back(area); }
    // Register a surface that catches actors moving down from above.
    void addLedge(Rect area) { ledges_.push_back(area); }
    // Register a damaging area for combat checks.
    void addHazard(Rect area) { hazards_.push_back(area); }
    // Share the solid rectangles with movement and collision handling.
    const std::vector<Rect>& solids() const { return solids_; }
    // Share one-way platforms with movement and landing checks.
    const std::vector<Rect>& ledges() const { return ledges_; }
    // Share damaging areas with the level's combat step.
    const std::vector<Rect>& hazards() const { return hazards_; }
    void render(Canvas& canvas, District district, Rect visible, float width) const;
private:
    std::vector<Rect> solids_, ledges_, hazards_;
};
}

// Physics

namespace pistachio {
// Return the corrected position, velocity and collision flags from a move.
struct Motion {
    Vec position, velocity;
    bool grounded{}, wall{};
};
// Resolve movement against solid platforms and one-way ledges.
class Physics {
public:
    Motion move(Rect body, Vec velocity, float dt, const std::vector<Rect>& solids,
                const std::vector<Rect>* ledges = nullptr) const;
    static constexpr float gravity = 1850.f;
};
}

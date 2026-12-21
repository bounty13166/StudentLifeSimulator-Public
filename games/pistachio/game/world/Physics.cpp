#include "world/Physics.hpp"
#include "graphics/Canvas.hpp"
#include <array>
#include <cmath>

// TileMap

namespace pistachio {
namespace {
// Repeat a tile across the visible part of a row.
void tileRow(Canvas& c, std::string_view id, Rect area, float cellWidth, Rect visible) {
    const float clipped = std::max(area.x, visible.x);
    for (float x = area.x + std::floor((clipped - area.x) / cellWidth) * cellWidth;
         x < area.right() && x < visible.right(); x += cellWidth) {
        const float remaining = area.right() - x;
        c.sprite(id, {x, area.y, std::min(remaining, cellWidth), area.h}, 0, false, false);
    }
}
}
// Draw the stage's solids, one-way ledges and hazards.
void TileMap::render(Canvas& c, District district, Rect visible, float worldWidth) const {
    static constexpr std::array<std::string_view, 3> top{"tiles/ledge", "tiles/beam", "tiles/honey"};
    static constexpr std::array<std::string_view, 3> fill{"tiles/sand", "tiles/stone", "tiles/brick"};
    const auto index = static_cast<std::size_t>(district);
    // Skip offscreen terrain and tile its visible top and sides.
    const auto draw = [&](Rect area) {
        if (!area.overlaps(visible) || area.x < 0 || area.x >= worldWidth) return;
        drawPlatform(c, area, district, false);
        const float topHeight = std::min(area.h, 37.f);
        for (float row = area.y + topHeight; row < area.bottom(); row += 57)
            tileRow(c, fill[index], {area.x, row, area.w, std::min(57.f, area.bottom() - row)}, 57, visible);
        tileRow(c, top[index], {area.x, area.y, area.w, topHeight},
                district == District::Street ? 141.f : 88.f, visible);
    };
    for (const auto area : solids_) draw(area);
    for (const auto area : ledges_) draw(area);
    // Draw visible hazards with a spike sprite or the procedural fallback.
    for (const auto area : hazards_) {
        if (!area.overlaps(visible)) continue;
        if (!c.sprite("tiles/spikes", area, 0, false, false)) drawPlatform(c, area, district, true);
    }
}
}

// Physics

namespace pistachio {
// Resolve horizontal travel first so vertical checks use the updated footprint.
Motion Physics::move(Rect body, Vec velocity, float dt, const std::vector<Rect>& solids,
                           const std::vector<Rect>* ledges) const {
    Motion result{{body.x, body.y}, velocity, false, false};
    if (dt <= 0) return result;
    auto horizontal = velocity.x * dt;
    // Clip sideways travel to the nearest wall overlapping the body's height.
    for (const Rect solid : solids) {
        if (body.y >= solid.bottom() || body.bottom() <= solid.y) continue;
        if (horizontal > 0 && body.right() <= solid.x)
            horizontal = std::min(horizontal, solid.x - body.right());
        else if (horizontal < 0 && body.x >= solid.right())
            horizontal = std::max(horizontal, solid.right() - body.x);
    }
    body.x += horizontal;
    result.wall = horizontal != velocity.x * dt;
    if (result.wall) result.velocity.x = 0;
    auto vertical = velocity.y * dt;
    // Catch downward motion on the top of a one-way ledge.
    if (vertical > 0 && ledges) {
        for (const Rect ledge : *ledges)
            if (body.x < ledge.right() && body.right() > ledge.x && body.bottom() <= ledge.y + .01f)
                vertical = std::min(vertical, std::max(0.f, ledge.y - body.bottom()));
    }
    // Limit vertical travel against floors and ceilings.
    for (const Rect solid : solids) {
        if (body.x >= solid.right() || body.right() <= solid.x) continue;
        if (vertical > 0 && body.bottom() <= solid.y)
            vertical = std::min(vertical, solid.y - body.bottom());
        else if (vertical < 0 && body.y >= solid.bottom())
            vertical = std::max(vertical, solid.bottom() - body.y);
    }
    body.y += vertical;
    // Record a landing only when the blocked movement was downward.
    if (vertical != velocity.y * dt) {
        result.grounded = velocity.y > 0;
        result.velocity.y = 0;
    }
    result.position = {body.x, body.y};
    return result;
}
}

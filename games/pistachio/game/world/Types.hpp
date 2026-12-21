#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>

namespace pistachio {
// Represent a position or displacement in game coordinates.
struct Vec {
    float x{}, y{};
    // Add matching components to combine two displacements.
    Vec operator+(Vec other) const { return {x + other.x, y + other.y}; }
    // Subtract matching components to find an offset.
    Vec operator-(Vec other) const { return {x - other.x, y - other.y}; }
    // Scale both components by the same factor.
    Vec operator*(float scale) const { return {x * scale, y * scale}; }
};
// Store an axis-aligned rectangle for drawing and collision checks.
struct Rect {
    float x{}, y{}, w{}, h{};
    // Find the horizontal coordinate of the far edge.
    float right() const { return x + w; }
    // Find the vertical coordinate of the bottom edge.
    float bottom() const { return y + h; }
    // Find the midpoint used for aiming and drawing.
    Vec center() const { return {x + w / 2, y + h / 2}; }
    // Test for positive overlap on both axes.
    bool overlaps(Rect b) const {
        return x < b.right() && right() > b.x && y < b.bottom() && bottom() > b.y;
    }
};
// Store the red, green, blue and alpha channels used by the canvas.
struct Color { std::uint8_t r, g, b, a{255}; };
// Identify which side an attack or target belongs to.
enum class Team { Player, Dessert };
// Index the player's available weapons.
enum class WeaponSlot { Fists, Knife, Gun, Bomb, Count };
// Identify sound events shared by gameplay and playback.
enum class Cue { Jump, Attack, Hit, Pickup, Checkpoint, Clear, Explosion, Defeat, Fall,
                 Sticky, Dazed, Singed, Unsteady, Freeze, Jammed, Heavy, Count };
// Identify temporary status effects from enemy hits.
enum class Ailment { None, Sticky, Dazed, Singed, Unsteady, Frozen, Jammed, Heavy };
// Keep an ailment's label, color and sound cue together.
struct AilmentInfo { std::string_view label; Color color; Cue sound; };
// Look up the display information for an ailment.
inline const AilmentInfo& ailmentInfo(Ailment ailment) {
    static constexpr AilmentInfo effects[]{
        {"", {255, 255, 255}, Cue::Hit},
        {"STICKY", {184, 236, 102}, Cue::Sticky},
        {"DAZED", {243, 202, 126}, Cue::Dazed},
        {"SINGED", {255, 150, 86}, Cue::Singed},
        {"UNSTEADY", {255, 210, 130}, Cue::Unsteady},
        {"FROZEN", {156, 237, 255}, Cue::Freeze},
        {"GUN JAMMED", {228, 135, 93}, Cue::Jammed},
        {"WEIGHED DOWN", {234, 166, 249}, Cue::Heavy}
    };
    return effects[static_cast<int>(ailment)];
}

// Carry the health loss, knockback and status effects of one hit.
struct Damage {
    int points{};
    Vec impulse{};
    float slowSeconds{};
    Ailment ailment{Ailment::None};
    float ailmentSeconds{};
};
// Record movement and action input for a single update.
struct Controls {
    int move{};
    bool sprint{}, jump{}, attack{};
    int slot{-1};
};
// Convert a horizontal offset into a facing direction.
inline int direction(float x) { return x < 0 ? -1 : 1; }
inline constexpr float viewWidth = 1280, viewHeight = 720;
}

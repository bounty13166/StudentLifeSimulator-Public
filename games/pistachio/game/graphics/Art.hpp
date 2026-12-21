#pragma once
#include "world/Types.hpp"

namespace pistachio {
class Canvas;
// Identify the visual theme used for terrain and scenery.
enum class District { Street, Shop, Factory };
// Draw scenery layers using game coordinates.
void drawBackdrop(Canvas& canvas, District district, float camera, float age);
void drawPlatform(Canvas& canvas, Rect rect, District district, bool hazard);
// Draw actors with their selected animation and facing direction.
void drawPlayer(Canvas& canvas, Rect body, float age, int facing, bool flash,
                bool grounded, bool running, WeaponSlot weapon, float swing, std::string_view clip, float time);
void drawDessert(Canvas& canvas, std::string_view art, Rect body, float age, int facing, bool flash,
                 std::string_view clip = "idle", float time = -1);
}

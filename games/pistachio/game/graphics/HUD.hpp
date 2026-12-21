#pragma once
namespace pistachio {
class Canvas;
class Level;
// Draw level and player information in screen coordinates.
class HUD {
public:
    void render(Canvas& canvas, const Level& level, float intro, float notice, bool checkpointNotice) const;
};
}

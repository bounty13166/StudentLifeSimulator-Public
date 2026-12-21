#pragma once
#include "world/Types.hpp"
#include <initializer_list>

namespace pistachio {
// Define the shape, text and sprite operations available to game objects.
class Canvas {
public:
    virtual ~Canvas() = default;
    virtual void box(Rect area, Color color) = 0;
    virtual void disc(Vec center, float radius, Color color) = 0;
    virtual void polygon(std::initializer_list<Vec> points, Color color) = 0;
    virtual void text(Vec position, std::string_view words, unsigned size, Color color) = 0;
    virtual bool sprite(std::string_view id, Rect area, float time, bool flip, bool flash) = 0;
    // Use the default sprite when the canvas has no pose-specific renderer.
    virtual bool animatedSprite(std::string_view id, std::string_view, Rect area,
                                float time, bool flip, bool flash) {
        return sprite(id, area, time, flip, flash);
    }
};
// Add camera transforms for switching between the world and the HUD.
class SceneCanvas : public Canvas {
public:
    // Allow canvases to ignore optional camera shake.
    virtual void shake(Vec) {}
    virtual void screen() = 0;
    virtual void world(float left) = 0;
};
}

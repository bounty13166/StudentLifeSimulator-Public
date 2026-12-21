#pragma once
#include "graphics/Animation.hpp"
#include <QPixmap>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include "world/Types.hpp"
#include <QPainter>

// Assets

namespace pistachio {
// Index loaded textures and animation clips by their asset names.
class Assets {
public:
    // Keep the normal sprite image and lazily generated damage tint together.
    class Texture {
    public:
        explicit Texture(QPixmap pixels);
        // Expose the source image dimensions for validating frame rectangles.
        QSize size() const { return pixels_.size(); }
        const QPixmap& pixels(bool flash) const;
    private:
        QPixmap pixels_;
        mutable QPixmap flash_;
    };

    // Pair a texture with the animation that selects crops from it.
    struct Clip {
        std::shared_ptr<const Texture> texture;
        Animation animation;
    };
    void load(const std::filesystem::path& assets, QColor skin = {}, QColor shirt = {});
    const Clip* find(std::string_view id) const;
private:
    std::shared_ptr<const Texture> texture(const std::filesystem::path& file, QColor skin = {}, QColor shirt = {});
    std::map<std::filesystem::path, std::shared_ptr<const Texture>> textures_;
    std::map<std::string, Clip, std::less<>> clips_;
};
}

// SpriteRenderer

namespace pistachio {
class Assets;
// Place and draw atlas frames with their stored pivots.
class SpriteRenderer {
public:
    // Borrow the asset collection used for clip lookup.
    explicit SpriteRenderer(const Assets& assets) : assets_(assets) {}
    bool draw(QPainter& painter, std::string_view id, std::string_view pose,
              Rect area, float seconds, bool flip, bool flash) const;
private:
    const Assets& assets_;
};
}

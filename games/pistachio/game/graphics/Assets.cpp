#include "graphics/Assets.hpp"
#include <QFileInfo>
#include <QImage>
#include <array>
#include <cmath>
#include <fstream>
#include <utility>

// Assets

namespace pistachio {
// Retain the source pixels for normal and hit-flash rendering.
Assets::Texture::Texture(QPixmap pixels) : pixels_(std::move(pixels)) {}

// Create the tinted hit-flash image on first use and reuse it thereafter.
const QPixmap& Assets::Texture::pixels(bool flash) const {
    if (!flash) return pixels_;
    // Build the tinted copy once on the first damage flash.
    if (flash_.isNull()) {
        auto tinted = pixels_.toImage().convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < tinted.height(); ++y) {
            auto* row = reinterpret_cast<QRgb*>(tinted.scanLine(y));
            for (int x = 0; x < tinted.width(); ++x) {
                const auto pixel = row[x];
                row[x] = qRgba(qRed(pixel), qGreen(pixel) * 164 / 255,
                               qBlue(pixel) * 144 / 255, qAlpha(pixel));
            }
        }
        flash_ = QPixmap::fromImage(std::move(tinted));
        flash_.setDevicePixelRatio(1);
    }
    return flash_;
}

// Cache each loaded texture and apply the player's selected colors where masked.
std::shared_ptr<const Assets::Texture> Assets::texture(const std::filesystem::path& file, QColor skin, QColor shirt) {
    const auto cached = textures_.find(file);
    if (cached != textures_.end()) return cached->second;
    std::error_code error;
    if (!std::filesystem::is_regular_file(file, error)) return {};
    QPixmap image(QFileInfo(file).filePath());
    if (image.isNull()) return {};
    // Use the matching pose mask to distinguish skin from fabric.
    if (skin.isValid() && shirt.isValid()) {
        const auto maskPath = file.parent_path().parent_path() / "player_masks" / file.filename();
        const QImage mask(QFileInfo(maskPath).filePath());
        // Apply the mask only when it matches the source image dimensions.
        if (!mask.isNull() && mask.size() == image.size()) {
            auto frame = image.toImage().convertToFormat(QImage::Format_ARGB32);
            for (int y = 0; y < frame.height(); ++y) {
                auto* row = reinterpret_cast<QRgb*>(frame.scanLine(y));
                for (int x = 0; x < frame.width(); ++x) {
                    const QRgb material = mask.pixel(x, y);
                    const int value = std::max(qRed(material), qGreen(material));
                    if (!value) continue;
                    const QColor base = qRed(material) ? skin : shirt;
                    // Keep the midtones true to the selected swatch. Lift highlights toward
                    // warm light so a dark face retains readable features at sprite size.
                    const double shadow = std::min(1., .35 + .65 * value / 167.);
                    const double glow = std::max(0., (value - 202.) / 53.) * .37;
                    const auto channel = [&](int component, int light) {
                        return qRound(component * shadow * (1. - glow) + light * glow);
                    };
                    row[x] = qRgba(channel(base.red(), 255), channel(base.green(), 230),
                                   channel(base.blue(), 203), qAlpha(row[x]));
                }
            }
            image = QPixmap::fromImage(frame);
        }
    }
    image.setDevicePixelRatio(1);
    return textures_.emplace(file, std::make_shared<Texture>(std::move(image))).first->second;
}
// Register atlas animations, legacy sprite strips and background panoramas.
void Assets::load(const std::filesystem::path& assets, QColor skin, QColor shirt) {
    const auto processed = assets / "processed";
    std::ifstream index(processed / "atlas.txt");
    std::string marker;
    int version{};
    // Read frame records only for the supported atlas format.
    if (index >> marker >> version; marker == "pistachio-atlas" && version == 1) {
        std::string id, filename;
        int loop{}, count{};
        float fps{};
        // Read each clip's frame list, texture path and playback settings.
        while (index >> id >> filename >> fps >> loop >> count) {
            if (count < 1 || count > 200) break;
            std::vector<AnimationFrame> frames(static_cast<std::size_t>(count));
            for (auto& f : frames) index >> f.x >> f.y >> f.w >> f.h >> f.pivot.x >> f.pivot.y;
            if (!index) break;
            const std::filesystem::path relative(filename);
            if (relative.has_root_path() || filename.find("..") != std::string::npos ||
                relative.extension() != ".png" || !std::isfinite(fps) || fps <= 0 || fps > 120) continue;
            const bool player = id.rfind("player/", 0) == 0;
            auto image = player ? texture(processed / relative, skin, shirt) : texture(processed / relative);
            if (!image) continue;
            const auto size = image->size();
            // Check that every crop and pivot falls inside its source image or frame.
            const auto valid = [size](const AnimationFrame& f) {
                return f.x >= 0 && f.y >= 0 && f.w > 0 && f.h > 0 &&
                    static_cast<std::int64_t>(f.x) + f.w <= size.width() &&
                    static_cast<std::int64_t>(f.y) + f.h <= size.height() &&
                    f.pivot.x >= 0 && f.pivot.x <= f.w && f.pivot.y >= 0 && f.pivot.y <= f.h;
            };
            if (std::all_of(frames.begin(), frames.end(), valid))
                clips_.try_emplace(id, Clip{std::move(image), Animation(std::move(frames), fps, loop != 0)});
        }
    }
    static constexpr std::array ids{"player", "jar", "ashtota", "konafa", "croissant", "icecream", "dubai", "king"};
    // Accept older square-cell sprite strips as additional clips.
    for (const auto* id : ids) {
        const auto path = assets / "sprites" / (std::string(id) + ".png");
        auto image = std::string_view(id) == "player" ? texture(path, skin, shirt) : texture(path);
        if (!image) continue;
        const auto size = image->size();
        if (size.height() == 0 || size.width() % size.height() != 0) continue;
        const auto cell = size.height();
        std::vector<AnimationFrame> frames;
        for (int x = 0; x < size.width(); x += cell)
            frames.push_back({x, 0, cell, cell, {cell / 2.f, static_cast<float>(cell)}});
        clips_.try_emplace(id, Clip{std::move(image), Animation(std::move(frames), 9.f, true)});
    }
    // Register each panorama as a single-frame background.
    for (int zone = 1; zone <= 3; ++zone) {
        const auto name = "bg" + std::to_string(zone);
        auto image = texture(assets / "panoramas" / (name + ".png"));
        if (!image) continue;
        const auto size = image->size();
        const AnimationFrame frame{0, 0, size.width(), size.height(),
                                   {size.width() / 2.f, static_cast<float>(size.height())}};
        clips_.try_emplace("backgrounds/" + name, Clip{std::move(image), Animation({frame}, 1.f, true)});
    }
}
// Look up an animation by ID and return a null pointer for missing artwork.
const Assets::Clip* Assets::find(std::string_view id) const {
    const auto found = clips_.find(id);
    return found == clips_.end() ? nullptr : &found->second;
}
}

// SpriteRenderer

namespace pistachio {
namespace {
// Look up the requested animation and its fallback clip.
const Assets::Clip* findClip(const Assets& assets, std::string_view id, std::string_view pose) {
    if (!pose.empty()) {
        std::string key(id);
        key += '/';
        key += pose;
        if (const auto* clip = assets.find(key)) return clip;
    }
    return assets.find(id);
}
}
// Align the frame by its pivot and apply facing and hit-flash effects.
bool SpriteRenderer::draw(QPainter& painter, std::string_view id, std::string_view pose,
                          Rect area, float seconds, bool flip, bool flash) const {
    const auto* clip = findClip(assets_, id, pose);
    if (!clip || area.w <= 0 || area.h <= 0) return false;
    const auto& frame = clip->animation.frame(seconds);
    painter.save();
    painter.translate(std::round(area.center().x), std::round(area.bottom()));
    painter.scale(flip ? -area.w / frame.w : area.w / frame.w, area.h / frame.h);
    painter.drawPixmap(QRectF(-frame.pivot.x, -frame.pivot.y, frame.w, frame.h),
                       clip->texture->pixels(flash), QRectF(frame.x, frame.y, frame.w, frame.h));
    painter.restore();
    return true;
}
}

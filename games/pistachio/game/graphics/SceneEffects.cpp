#include "graphics/SceneEffects.hpp"
#include <cmath>
#include "graphics/Canvas.hpp"
#include <array>

// Camera

namespace pistachio {
namespace { constexpr float deathShakeSeconds = .38f; }
// Start the timed camera effect for a player death.
void Camera::startDeathShake() { shakeTime_ = deathShakeSeconds; }
// Fade the death flash with the square of its remaining time.
float Camera::deathFlash() const {
    const float fade = shakeTime_ / deathShakeSeconds;
    return fade * fade;
}
// Reposition the view immediately while keeping it inside the level.
void Camera::snap(float target, float width) {
    left_ = std::clamp(target - viewWidth * .43f, 0.f, std::max(0.f, width - viewWidth));
}
// Smoothly follow the player with an offset in the direction of travel.
void Camera::update(float target, float lookAhead, float width, float dt) {
    const float desired = std::clamp(target + lookAhead - viewWidth * .43f, 0.f,
                                     std::max(0.f, width - viewWidth));
    left_ += (desired - left_) * (1.f - std::exp(-5.8f * dt));
}
// Reduce the shake amplitude as the death effect expires.
void Camera::tickShake(float dt) {
    shakeTime_ = std::max(0.f, shakeTime_ - dt);
    const float elapsed = deathShakeSeconds - shakeTime_;
    const float strength = 6.f * shakeTime_ / deathShakeSeconds;
    shakeOffset_ = {std::sin(elapsed * 79) * strength, std::sin(elapsed * 61) * strength * .45f};
}
}

// Background

namespace pistachio {
// Paint the district's background layers with camera-relative scrolling.
void Background::render(Canvas& c, District district, float camera, float age) const {
    static constexpr std::array<std::string_view, 3> scenes{
        "backgrounds/street", "backgrounds/factory", "backgrounds/palace"
    };
    static constexpr std::array<std::string_view, 3> panoramas{
        "backgrounds/bg1", "backgrounds/bg2", "backgrounds/bg3"
    };
    constexpr float panelWidth = 1320;
    const auto index = static_cast<std::size_t>(district);
    constexpr float panoramaHeight = 756.f, panoramaWidth = panoramaHeight * 3.f;
    const float pan = std::clamp(14.f + camera * .225f, 14.f, panoramaWidth - viewWidth - 14.f);
    // Shade the panoramic art so moving actors remain visible.
    if (c.sprite(panoramas[index], {-pan, -14, panoramaWidth, panoramaHeight}, 0, false, false)) {
        c.box({-14, -14, viewWidth + 28, viewHeight + 28}, {21, 16, 32, 79});
        c.box({-14, 610, viewWidth + 28, 125}, {29, 22, 40, 40});
        return;
    }
    const auto whole = static_cast<int>(std::floor(camera * .29f / panelWidth));
    const float offset = camera * .29f - whole * panelWidth;
    const bool mirrored = district != District::Street;
    // Draw the procedural district if the tiled scene artwork is also missing.
    if (!c.sprite(scenes[index], {-offset, 0, panelWidth, viewHeight}, 0, mirrored && whole % 2 != 0, false)) {
        drawBackdrop(c, district, camera, age);
        return;
    }
    if (offset + viewWidth > panelWidth)
        c.sprite(scenes[index], {panelWidth - offset, 0, panelWidth, viewHeight}, 0, mirrored && whole % 2 == 0, false);
    c.box({0, 0, viewWidth, viewHeight}, {37, 26, 52, 84});
    c.box({0, 618, viewWidth, 102}, {35, 21, 40, 110});
    // Drift small highlights across the background.
    for (int i = 0; i < 21; ++i) {
        const float x = std::fmod(5000 + i * 211.f - camera * .54f + age * 7, viewWidth);
        const float y = 108 + (i * 97 % 487) + std::sin(age + i) * 8.f;
        c.box({x, y, 3, 3}, {255, 217, 145, static_cast<std::uint8_t>(42 + i % 4 * 8)});
    }
}
}

// Particles

namespace pistachio {
namespace {
// Group the rendering and emission settings for one effect.
struct Profile { int pieces; float lifetime; float speed; std::string_view art; };
constexpr Profile profiles[]{
    {4, .16f, 102.f, ""}, {5, .16f, 130.f, "effects/slash"},
    {6, .115f, 166.f, "effects/gun"}, {8, .31f, 162.f, ""},
    {27, .42f, 330.f, "effects/bomb"}, {7, .38f, 122.f, ""},
    {12, .39f, 208.f, ""}
};
// Look up the settings for the requested particle effect.
const Profile& profile(Effect effect) { return profiles[static_cast<std::size_t>(effect)]; }
}
// Create a flash and a burst of particles at the impact point.
void Particles::emitEffect(Effect effect, Vec center, Color color, float size, int facing) {
    const auto& spec = profile(effect);
    if (flashes_.size() < 80 && (effect == Effect::Slash || effect == Effect::Muzzle || effect == Effect::Chocolate))
        flashes_.push_back({effect, center, color, spec.lifetime, spec.lifetime, size, facing});
    // Limit the total number of live particles when emitting a new burst.
    for (int i = 0; i < spec.pieces && particles_.size() < 1024; ++i) {
        const float angle = (nextPattern_++ % 197) * 2.399963f;
        const float velocity = spec.speed * (.45f + .55f * (i % 7) / 6);
        const auto shade = effect == Effect::Chocolate && i % 3 == 1 ? Color{92, 47, 36} : color;
        particles_.push_back({center, {std::cos(angle) * velocity, std::sin(angle) * velocity - 32.f},
                              shade, spec.lifetime, spec.lifetime, 2.5f + static_cast<float>(i % 5)});
    }
}
// Add a floating caption for points earned.
void Particles::score(Vec position, int points, Color color) {
    if (points > 0 && captions_.size() < 96) captions_.push_back({position, points, color, .74f});
}
// Move effects forward and remove particles, flashes and captions that have expired.
void Particles::update(float dt) {
    // Integrate particle motion and reduce each particle's remaining lifetime.
    for (auto& particle : particles_) {
        particle.time -= dt;
        particle.position = particle.position + particle.velocity * dt;
        particle.velocity.y += 465 * dt;
    }
    for (auto& flash : flashes_) flash.time -= dt;
    // Move score captions upward as they age.
    for (auto& caption : captions_) {
        caption.time -= dt;
        caption.position.y -= 53 * dt;
    }
    const auto expired = [](const auto& element) { return element.time <= 0; };
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(), expired), particles_.end());
    flashes_.erase(std::remove_if(flashes_.begin(), flashes_.end(), expired), flashes_.end());
    captions_.erase(std::remove_if(captions_.begin(), captions_.end(), expired), captions_.end());
}
// Draw flashes, fading particles and floating score captions.
void Particles::render(Canvas& c) const {
    // Prefer the effect sprite and fall back to a fading shape.
    for (const auto& flash : flashes_) {
        const float t = flash.duration - flash.time;
        const float s = flash.size * (.65f + .35f * t / flash.duration);
        const Rect area{flash.center.x - s, flash.center.y - s * .74f, s * 2, s * 1.48f};
        if (c.sprite(profile(flash.effect).art, area, t, flash.facing < 0, false)) continue;
        auto color = flash.color;
        color.a = static_cast<std::uint8_t>(std::max(0.f, flash.time / flash.duration) * 115);
        // Shape slash flashes like blades and other fallback flashes like discs.
        if (flash.effect == Effect::Slash) {
            const auto p = flash.center;
            const float edge = flash.facing * s;
            c.polygon({{p.x - edge * .5f, p.y - s * .6f}, {p.x + edge * .6f, p.y - s * .48f},
                       {p.x + edge, p.y}, {p.x + edge * .6f, p.y + s * .48f},
                       {p.x - edge * .5f, p.y + s * .6f}, {p.x + edge * .44f, p.y}}, color);
        } else {
            c.disc(flash.center, s, color);
        }
    }
    // Fade each particle according to its remaining fraction of life.
    for (const auto& p : particles_) {
        auto color = p.color;
        color.a = static_cast<std::uint8_t>(p.time / p.duration * 230);
        c.box({p.position.x, p.position.y, p.size, p.size}, color);
    }
    // Center the score text above the impact and fade it near expiry.
    for (const auto& caption : captions_) {
        const std::string points = "+" + std::to_string(caption.points);
        const float x = caption.position.x - points.size() * 6.f;
        auto color = caption.color;
        color.a = static_cast<std::uint8_t>(std::min(1.f, caption.time * 4) * 255);
        c.text({x + 2, caption.position.y + 2}, points, 17, {32, 25, 40, color.a});
        c.text({x, caption.position.y}, points, 17, color);
    }
}
}

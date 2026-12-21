#pragma once
#include "world/Types.hpp"
#include "graphics/Art.hpp"
#include <string>
#include <vector>

// Camera

namespace pistachio {
// Follow the player within level bounds and animate the death shake.
class Camera {
public:
    void snap(float target, float worldWidth);
    void update(float target, float lookAhead, float worldWidth, float dt);
    // Supply the world coordinate at the viewport's left edge.
    float left() const { return left_; }
    // Supply the temporary drawing offset for a death shake.
    Vec shakeOffset() const { return shakeOffset_; }
    float deathFlash() const;
    void startDeathShake();
    void tickShake(float dt);
private:
    float left_{}, shakeTime_{};
    Vec shakeOffset_{};
};
}

// Background

namespace pistachio {
// Draw the scenery layers for a level behind the actors.
class Background {
public:
    void render(Canvas& canvas, District district, float camera, float age) const;
};
}

// Particles

namespace pistachio {
class Canvas;
// Identify the visual effect created by a gameplay event.
enum class Effect { Punch, Slash, Muzzle, Impact, Chocolate, Collect, Crate };
// Manage short-lived particles, flashes and floating score captions.
class Particles {
public:
    void emitEffect(Effect effect, Vec center, Color color, float size = 30.f, int facing = 1);
    void score(Vec position, int points, Color color);
    void update(float dt);
    void render(Canvas& canvas) const;
private:
    // Store one moving particle and its remaining lifetime.
    struct Particle { Vec position, velocity; Color color; float time, duration, size; };
    // Store one timed effect centered on an impact.
    struct Flash { Effect effect; Vec center; Color color; float time, duration, size; int facing; };
    // Track a floating score label until it fades.
    struct Caption { Vec position; int points; Color color; float time; };
    std::vector<Particle> particles_;
    std::vector<Flash> flashes_;
    std::vector<Caption> captions_;
    unsigned nextPattern_{};
};
}

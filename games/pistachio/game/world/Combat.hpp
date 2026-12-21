#pragma once
#include "world/Types.hpp"
#include "graphics/SceneEffects.hpp"
#include <vector>

// CombatTarget

namespace pistachio {
// Define what combat needs to locate, identify and damage a target.
class CombatTarget {
public:
    virtual ~CombatTarget() = default;
    virtual Rect combatBounds() const = 0;
    virtual Team team() const = 0;
    virtual bool alive() const = 0;
    virtual bool takeDamage(Damage damage) = 0;
};
}

// Combat

namespace pistachio {
// Select the projectile behavior associated with a shot.
enum class ShotStyle { Dessert, Caramel, Nutella };
// Carry the launch state, damage and appearance of a projectile.
struct Shot {
    Vec position, velocity;
    Team team{};
    Damage damage;
    Color color{255, 200, 90};
    float life{1.5f}, size{10}, gravity{}, blast{};
    ShotStyle style{ShotStyle::Dessert};
};
// Give actors a shared interface for attacks, effects and sound cues.
class CombatPort {
public:
    virtual ~CombatPort() = default;
    virtual void strike(Team source, Rect area, Damage damage, Color color, float radius = 0) = 0;
    virtual void hit(Team source, CombatTarget& target, Damage damage, Color color) = 0;
    virtual void launch(Shot shot) = 0;
    virtual void cue(Cue sound) = 0;
    virtual void effect(Effect effect, Vec center, Color color, float size = 30, int facing = 1) = 0;
};
// Collect combat requests and resolve them against level targets.
class Combat final : public CombatPort {
public:
    void beginStep(float dt);
    void strike(Team source, Rect area, Damage damage, Color color, float radius = 0) override;
    void hit(Team source, CombatTarget& target, Damage damage, Color color) override;
    void launch(Shot shot) override;
    void cue(Cue sound) override;
    void effect(Effect effect, Vec center, Color color, float size = 30, int facing = 1) override;
    void resolve(const std::vector<CombatTarget*>& targets);
    std::vector<Shot> takeShots();
    std::vector<Cue> takeCues();
    // Give gameplay code access to spawn score captions and effects.
    Particles& particles() { return particles_; }
    // Let rendering read the current particle system.
    const Particles& particles() const { return particles_; }
private:
    // Store an attack area and its damage until hit resolution.
    struct Hitbox { Team team; Rect area; Damage damage; Color color; float radius; };
    std::vector<Hitbox> hitboxes_;
    std::vector<Shot> shots_;
    std::vector<Cue> cues_;
    Particles particles_;
};
}

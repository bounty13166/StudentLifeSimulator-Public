#pragma once
#include "world/Types.hpp"
#include "world/Combat.hpp"

// GameObject

namespace pistachio {
class Canvas;
struct UpdateContext;
// Give level objects a position, collision bounds and update and draw interfaces.
class GameObject {
public:
    // Store the initial position and dimensions in world units.
    GameObject(Vec position, Vec size) : position_(position), size_(size) {}
    virtual ~GameObject() = default;
    // Read the object's top-left position.
    Vec position() const { return position_; }
    // Combine position and size into the object's rectangular bounds.
    Rect bounds() const { return {position_.x, position_.y, size_.x, size_.y}; }
    virtual void update(UpdateContext& context) = 0;
    virtual void render(Canvas& canvas) const = 0;
protected:
    // Let a derived actor update its location after moving.
    void setPosition(Vec position) { position_ = position; }
private:
    Vec position_;
    Vec size_;
};
}

// Character

namespace pistachio {
// Share movement, damage handling and collision state between the player and enemies.
class Character : public GameObject, public CombatTarget {
public:
    Character(Vec position, Vec size, int maxHealth, Team team);
    ~Character() override = default;
    // Expose health and status flags to gameplay and animation.
    int health() const { return health_; }
    // Report the ceiling used when healing.
    int maxHealth() const { return maxHealth_; }
    // Keep an actor alive while it has positive health.
    bool alive() const override { return health_ > 0; }
    // Report floor contact from the most recent move.
    bool grounded() const { return grounded_; }
    // Report whether a wall clipped the last horizontal move.
    bool hitWall() const { return hitWall_; }
    // Ignore ordinary hits during the immunity window.
    bool invulnerable() const { return immunity_ > 0; }
    // Report whether a slowdown still affects steering.
    bool slowed() const { return slow_ > 0; }
    // Use the stun timer to decide whether to show a hurt pose.
    bool hurting() const { return stun_ > 0; }
    // Expose current motion for animation and camera tracking.
    Vec velocity() const { return velocity_; }
    // Identify allies when resolving an attack.
    Team team() const override { return team_; }
    // Use the actor's full body rectangle for incoming hits.
    Rect combatBounds() const override { return bounds(); }
    void heal(int amount);
    bool takeDamage(Damage damage) override;
protected:
    bool applyDamage(Damage damage, bool ignoreImmunity);
    void advanceTimers(float dt);
    void move(UpdateContext& context);
    void steer(float target, float acceleration, float dt);
    void leap(float speed);
    void relocate(Vec position);
    void grantImmunity(float seconds);
    // Let enemy armor adjust the damage that reaches health.
    virtual int mitigate(int damage) const { return damage; }
    // Give ordinary characters a short immunity window after a hit.
    virtual float immunityDuration() const { return .16f; }
private:
    const int maxHealth_;
    int health_;
    Team team_;
    Vec velocity_{};
    float immunity_{}, stun_{}, slow_{};
    bool grounded_{}, hitWall_{};
};
}

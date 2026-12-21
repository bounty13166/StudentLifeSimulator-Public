#include "actors/Character.hpp"
#include "world/UpdateContext.hpp"
#include "world/Physics.hpp"

namespace pistachio {
// Start at full health and assign the team used for hit detection.
Character::Character(Vec position, Vec size, int maxHealth, Team team)
    : GameObject(position, size), maxHealth_(std::max(1, maxHealth)), health_(maxHealth_), team_(team) {}
// Limit healing to the missing health of a living character.
void Character::heal(int amount) {
    if (alive()) health_ += std::clamp(amount, 0, maxHealth_ - health_);
}
// Respect the immunity window for ordinary hits.
bool Character::takeDamage(Damage damage) { return applyDamage(damage, false); }
// Apply mitigated damage, knockback and temporary movement penalties.
bool Character::applyDamage(Damage damage, bool ignoreImmunity) {
    if (!alive() || (!ignoreImmunity && invulnerable()) || damage.points <= 0) return false;
    health_ -= std::clamp(mitigate(damage.points), 0, health_);
    immunity_ = immunityDuration();
    stun_ = team_ == Team::Player ? .16f : .09f;
    slow_ = std::max(slow_, damage.slowSeconds);
    velocity_ = damage.impulse;
    return true;
}
// Count down the effects of the last hit.
void Character::advanceTimers(float dt) {
    immunity_ = std::max(0.f, immunity_ - dt);
    stun_ = std::max(0.f, stun_ - dt);
    slow_ = std::max(0.f, slow_ - dt);
}
// Approach the requested horizontal speed within this frame's acceleration limit.
void Character::steer(float target, float acceleration, float dt) {
    if (stun_ > 0) return;
    if (slowed()) target *= .54f;
    const auto change = acceleration * dt;
    velocity_.x += std::clamp(target - velocity_.x, -change, change);
}
// Give an unstunned character upward velocity.
void Character::leap(float speed) {
    if (stun_ > 0) return;
    velocity_.y = -speed;
    grounded_ = false;
}
// Clear motion and collision flags when placing the character at a new position.
void Character::relocate(Vec position) {
    setPosition(position);
    velocity_ = {};
    stun_ = slow_ = 0;
    grounded_ = hitWall_ = false;
}
// Keep the longer of the current and requested immunity periods.
void Character::grantImmunity(float seconds) { immunity_ = std::max(immunity_, seconds); }
// Apply gravity, then keep the position and contact flags returned by collision handling.
void Character::move(UpdateContext& context) {
    velocity_.y = std::min(velocity_.y + Physics::gravity * context.dt, 1040.f);
    const auto result = context.physics.move(bounds(), velocity_, context.dt, context.platforms, context.ledges);
    setPosition(result.position);
    velocity_ = result.velocity;
    grounded_ = result.grounded;
    hitWall_ = result.wall;
}
}

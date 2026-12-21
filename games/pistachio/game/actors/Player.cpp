#include "actors/Player.hpp"
#include "world/UpdateContext.hpp"
#include "world/Combat.hpp"
#include "graphics/Art.hpp"
#include "graphics/Canvas.hpp"
#include <cmath>

namespace pistachio {
namespace {
// Convert a weapon slot into an inventory index.
std::size_t index(WeaponSlot slot) { return static_cast<std::size_t>(slot); }
}
// Equip the player's starting weapon at spawn.
Player::Player(Vec spawn) : Character(spawn, {42, 62}, startingLives, Team::Player) {
    obtain(WeaponSlot::Fists, 0);
}
// Create a missing weapon or replenish the existing slot.
void Player::obtain(WeaponSlot slot, int ammo) {
    auto& item = inventory_.at(index(slot));
    // Select a weapon automatically the first time it is obtained.
    if (!item) {
        item = makeWeapon(slot);
        selected_ = slot;
    }
    item->refill(ammo);
}
// Check whether the inventory contains this weapon.
bool Player::unlocked(WeaponSlot slot) const { return inventory_.at(index(slot)) != nullptr; }
// Access the currently selected weapon.
const Weapon& Player::weapon() const { return *inventory_[index(selected_)]; }
// Read ammunition from the requested inventory slot.
int Player::ammo(WeaponSlot slot) const {
    const auto& equipped = inventory_.at(index(slot));
    return equipped ? equipped->ammo() : 0;
}
// Spend one key if the player has one.
bool Player::useKey() {
    if (keys_ == 0) return false;
    --keys_;
    return true;
}
// Extend the duration of the selected power-up.
void Player::boost(PowerUp type, float seconds) {
    auto& timer = powers_.at(static_cast<std::size_t>(type));
    timer = std::max(timer, std::clamp(seconds, 0.f, 60.f));
}
// Apply a successful hit and remember its ailment.
bool Player::takeDamage(Damage damage) {
    if (damage.points <= 0 || remaining(PowerUp::Shield) > 0) return false;
    damage.points = 1;
    if (!Character::takeDamage(damage)) return false;
    // Start the status timer and briefly show the ailment's name above the player.
    if (damage.ailment != Ailment::None) {
        ailment_ = damage.ailment;
        ailmentTime_ = damage.ailmentSeconds;
        ailmentCallout_ = .95f;
    }
    return true;
}
// Apply fall damage even during ordinary hit immunity.
bool Player::takeFallDamage() { return applyDamage({1, {}, 0}, true); }
// Reset the player's motion and temporary state at the checkpoint.
void Player::respawn(Vec checkpoint) {
    relocate(checkpoint);
    grantImmunity(1.2f);
    jumpGrace_ = jumpBuffer_ = swing_ = 0;
    ailment_ = Ailment::None;
    ailmentTime_ = ailmentCallout_ = 0;
}
// Advance player timers and select the movement or attack animation.
void Player::update(UpdateContext& ctx) {
    // Keep advancing the death pose while ordinary actions are suspended.
    if (!alive()) {
        animator_.advance(Pose::Death, ctx.dt);
        return;
    }
    advanceTimers(ctx.dt);
    ailmentTime_ = std::max(0.f, ailmentTime_ - ctx.dt);
    ailmentCallout_ = std::max(0.f, ailmentCallout_ - ctx.dt);
    if (ailmentTime_ == 0) ailment_ = Ailment::None;
    for (auto& timer : powers_) timer = std::max(0.f, timer - ctx.dt);
    for (auto& item : inventory_) if (item) item->tick(ctx.dt);
    // Switch only to a valid slot containing an unlocked weapon.
    if (controls_.slot >= 0 && controls_.slot < static_cast<int>(WeaponSlot::Count)) {
        const auto slot = static_cast<WeaponSlot>(controls_.slot);
        if (unlocked(slot)) selected_ = slot;
    }

    updateMovement(ctx);
    const bool attacked = tryAttack(ctx);
    const bool running = std::abs(velocity().x) > 25;
    Pose pose = running ? Pose::Run : Pose::Idle;
    if (!grounded()) pose = Pose::Jump;
    if (swing_ > 0) pose = attackPose_;
    if (hurting()) pose = Pose::Hurt;
    animator_.advance(pose, ctx.dt, attacked);
    age_ += ctx.dt;
}

// Turn controls and active effects into horizontal motion and jumps.
void Player::updateMovement(UpdateContext& ctx) {
    const int input = std::clamp(controls_.move, -1, 1);
    if (input) facing_ = input;
    float speedMultiplier = remaining(PowerUp::Speed) > 0 ? 1.28f : 1.f;
    if (ailment_ == Ailment::Sticky) speedMultiplier *= .72f;
    const bool sprint = controls_.sprint && ailment_ != Ailment::Singed;
    float acceleration = grounded() ? 2860.f : 1820.f;
    if (ailment_ == Ailment::Dazed && !grounded()) acceleration *= .54f;
    if (ailment_ == Ailment::Unsteady && grounded()) acceleration *= .43f;
    steer(input * (sprint ? 460.f : 310.f) * speedMultiplier, acceleration, ctx.dt);

    // Accept jumps just after stepping off a ledge or just before landing.
    jumpGrace_ = grounded() ? .10f : std::max(0.f, jumpGrace_ - ctx.dt);
    jumpBuffer_ = controls_.jump ? .13f : std::max(0.f, jumpBuffer_ - ctx.dt);
    // Accept a buffered jump during the short ground-contact grace period.
    if (jumpGrace_ > 0 && jumpBuffer_ > 0) {
        const float jump = remaining(PowerUp::Jump) > 0 ? 915.f : 790.f;
        leap(ailment_ == Ailment::Heavy ? jump * .78f : jump);
        jumpGrace_ = jumpBuffer_ = 0;
        ctx.combat.cue(Cue::Jump);
    }
    move(ctx);
}

// Attempt the selected weapon's attack and start its pose on success.
bool Player::tryAttack(UpdateContext& ctx) {
    swing_ = std::max(0.f, swing_ - ctx.dt);
    const bool gunJammed = ailment_ == Ailment::Jammed && selected_ == WeaponSlot::Gun;
    if (!controls_.attack || gunJammed) return false;

    const Vec origin = bounds().center() + Vec{facing_ * 16.f, 1};
    auto& equipped = *inventory_[index(selected_)];
    if (!equipped.attack({origin, facing_, ctx.combat})) return false;
    attackPose_ = equipped.attackPose();
    swing_ = .22f;
    return true;
}
// Draw the player with the current facing, animation and hit effects.
void Player::render(Canvas& canvas) const {
    const bool flash = invulnerable() && static_cast<int>(age_ * 18) % 2 == 0;
    drawPlayer(canvas, bounds(), age_, facing_, flash, grounded(), std::abs(velocity().x) > 25,
               selected_, swing_, animator_.clip(), animator_.time());
    if (alive() && remaining(PowerUp::Shield) > 0)
        canvas.disc(bounds().center(), 38, {123, 205, 247, 47});
    if (alive() && slowed()) {
        const auto b = bounds();
        canvas.box({b.x - 4, b.bottom() - 7, b.w + 8, 6}, {129, 238, 249, 175});
    }
    // Display the active ailment briefly above the player's head.
    if (alive() && ailment_ != Ailment::None && ailmentCallout_ > 0) {
        const auto& info = ailmentInfo(ailment_);
        const float width = static_cast<float>(info.label.size()) * 14.f;
        const Vec label{bounds().center().x - width / 2, bounds().y - 37 - (1.f - ailmentCallout_) * 21};
        canvas.box({label.x - 8, label.y - 5, width + 16, 29}, {30, 25, 45, 229});
        canvas.text(label, info.label, 19, info.color);
    }
}
}

#include "actors/Items.hpp"
#include "world/UpdateContext.hpp"
#include "actors/Player.hpp"
#include "graphics/Canvas.hpp"
#include <utility>
#include "world/Combat.hpp"
#include "world/Physics.hpp"
#include <cmath>

// Crate

namespace pistachio {
// Store the contents and lock state at the crate's starting position.
Crate::Crate(Vec position, std::string loot, int amount, bool locked)
    : GameObject(position, {46, 46}), loot_(std::move(loot)), amount_(amount), locked_(locked) {}
// Check whether the player can open the locked crate.
void Crate::update(UpdateContext& ctx) {
    const auto b = bounds();
    // Spend one key when a living player reaches a locked crate.
    if (alive() && locked_ && ctx.player.alive() && Rect{b.x - 14, b.y - 12, b.w + 28, b.h + 12}.overlaps(ctx.player.bounds()) &&
        ctx.player.useKey()) {
        durability_ = 0;
    }
}
// Decide whether a hit can break this crate.
bool Crate::takeDamage(Damage damage) {
    if (!alive() || locked_ || damage.points <= 0) return false;
    durability_ = std::max(0, durability_ - damage.points);
    return true;
}
// Draw the crate and its lock indicator.
void Crate::render(Canvas& c) const {
    const auto b = bounds();
    // Draw a wooden box when the requested sprite is unavailable.
    if (!c.sprite(locked_ ? "tiles/mystery" : "tiles/crate", b, 0, false, false)) {
        c.box(b, {113, 58, 43});
        c.box({b.x + 4, b.y + 4, b.w - 8, b.h - 8}, {201, 131, 71});
        c.polygon({{b.x + 5, b.y + 5}, {b.x + 11, b.y + 5}, {b.right() - 4, b.bottom() - 5},
                    {b.right() - 10, b.bottom() - 5}}, {113, 58, 43});
    }
    if (locked_) c.text({b.x + 4, b.y - 13}, "KEY", 12, {255, 222, 119});
}
}

// Pickup

namespace pistachio {
// Store the collection reward and enable physics for tossed items.
Pickup::Pickup(Vec position, Vec size, std::string_view art, std::string_view label, Color color,
               int amount, Vec impulse)
    : GameObject(position, size), art_(art), label_(label), color_(color), amount_(std::max(0, amount)),
      velocity_(impulse), recovery_(position), physicsDriven_(impulse.x != 0 || impulse.y != 0) {}
// Move tossed loot and apply its reward on contact with the player.
void Pickup::update(UpdateContext& ctx) {
    age_ += ctx.dt;
    // Let loose loot bounce until it settles.
    if (physicsDriven_ && !settled_) {
        velocity_.y += 940 * ctx.dt;
        const auto motion = ctx.physics.move(bounds(), velocity_, ctx.dt, ctx.platforms, ctx.ledges);
        setPosition(motion.position);
        if (motion.wall) velocity_.x *= -.45f;
        // Bounce on a landing and cancel upward motion on a ceiling hit.
        if (motion.velocity.y != velocity_.y) {
            if (motion.grounded) {
                velocity_.x *= .63f;
                velocity_.y *= -.41f;
                settled_ = std::abs(velocity_.y) < 47;
            } else {
                velocity_.y = 0;
            }
        }
        // Recover a fallen pickup at its original drop position.
        if (position().y > 770) {
            setPosition(recovery_);
            velocity_ = {};
        }
    }
    // Delay collection briefly so newly tossed loot is visible.
    if (!collected_ && ctx.player.alive() && (!physicsDriven_ || age_ > .12f) &&
        bounds().overlaps(ctx.player.bounds())) {
        score_ = apply(ctx.player);
        ctx.combat.cue(Cue::Pickup);
        collected_ = true;
    }
}
// Draw the pickup sprite or a labeled diamond when its artwork is unavailable.
void Pickup::render(Canvas& canvas) const {
    auto c = bounds().center();
    if (!physicsDriven_) c.y += std::sin(age_ * 4) * 5;
    const auto radius = bounds().w * .48f;
    canvas.disc(c, radius * 1.35f, {color_.r, color_.g, color_.b, 32});
    if (canvas.sprite(art_, {c.x - radius, c.y - radius, radius * 2, radius * 2}, age_, false, false)) return;
    canvas.polygon({{c.x, c.y - radius}, {c.x + radius, c.y},
                    {c.x, c.y + radius}, {c.x - radius, c.y}}, color_);
    canvas.text({c.x - static_cast<float>(label_.size()) * 4, c.y - 6}, label_, 12, {32, 32, 49});
}

// Choose the appearance and reward tier for a normal or golden nut.
PistachioPickup::PistachioPickup(Vec p, Vec impulse, bool golden)
    : Pickup(p, {26, 27}, golden ? "items/golden" : "items/pistachio",
             golden ? "G" : "P", golden ? Color{255, 210, 89} : Color{202, 242, 100}, 0, impulse), golden_(golden) {}
// Count one collected nut and return its score value.
int PistachioPickup::apply(Player& player) const { player.collectNut(); return golden_ ? 50 : 10; }

namespace {
// Restore lives when collected.
class LifePickup final : public Pickup {
public: LifePickup(Vec position, int lives);
private: int apply(Player& player) const override;
};
// Unlock or replenish the specified weapon slot.
class AmmoPickup final : public Pickup {
public: AmmoPickup(Vec position, int amount, WeaponSlot slot);
private:
    int apply(Player& player) const override;
    WeaponSlot slot_;
};
// Supply ammunition for the bomb slot.
class BombPickup final : public Pickup {
public: BombPickup(Vec position, int amount);
private: int apply(Player& player) const override;
};
// Grant a timed movement-speed boost.
class SpeedBoostPickup final : public Pickup {
public: SpeedBoostPickup(Vec position, int duration);
private: int apply(Player& player) const override;
};
// Grant a timed jump boost.
class JumpBoostPickup final : public Pickup {
public: JumpBoostPickup(Vec position, int duration);
private: int apply(Player& player) const override;
};
// Grant temporary protection.
class ShieldPickup final : public Pickup {
public: ShieldPickup(Vec position, int duration);
private: int apply(Player& player) const override;
};
// Award points on collection.
class BonusScorePickup final : public Pickup {
public: BonusScorePickup(Vec position, int points);
private: int apply(Player& player) const override;
};
// Add keys to the player's inventory.
class KeyPickup final : public Pickup {
public: KeyPickup(Vec position, int amount);
private: int apply(Player& player) const override;
};

// Choose the health pickup label and color from its life count.
LifePickup::LifePickup(Vec position, int lives)
    : Pickup(position, {43, 47}, "items/health", lives > 1 ? "+2" : "+1",
             lives > 1 ? Color{252, 192, 117} : Color{154, 238, 152}, lives) {}
// Restore the configured number of lives without adding score.
int LifePickup::apply(Player& player) const { player.restoreLives(amount()); return 0; }
// Use the weapon's supply symbol and color for the pickup.
AmmoPickup::AmmoPickup(Vec p, int n, WeaponSlot slot)
    : Pickup(p, {43, 47}, slot == WeaponSlot::Knife ? "weapons/knife" : "items/ammo",
             weaponSupply(slot).symbol, weaponSupply(slot).color, n), slot_(slot) {}
// Unlock or refill the weapon associated with this supply.
int AmmoPickup::apply(Player& p) const { p.obtain(slot_, amount()); return 0; }
// Store the bomb count with the bomb pickup artwork.
BombPickup::BombPickup(Vec p, int n) : Pickup(p, {43, 47}, "items/bomb", "N", {255, 136, 110}, n) {}
// Add the specified bombs to the player's bomb slot.
int BombPickup::apply(Player& p) const { p.obtain(WeaponSlot::Bomb, amount()); return 0; }
// Store the duration carried by the speed pickup.
SpeedBoostPickup::SpeedBoostPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/speed", "S", {255, 208, 120}, n) {}
// Apply the stored duration to the player's speed timer.
int SpeedBoostPickup::apply(Player& p) const { p.boost(PowerUp::Speed, static_cast<float>(amount())); return 0; }
// Store the duration carried by the jump pickup.
JumpBoostPickup::JumpBoostPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/jump", "J", {174, 226, 252}, n) {}
// Apply the stored duration to the player's jump timer.
int JumpBoostPickup::apply(Player& p) const { p.boost(PowerUp::Jump, static_cast<float>(amount())); return 0; }
// Store the duration carried by the shield pickup.
ShieldPickup::ShieldPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/shield", "D", {129, 219, 255}, n) {}
// Apply the stored duration to the player's shield timer.
int ShieldPickup::apply(Player& p) const { p.boost(PowerUp::Shield, static_cast<float>(amount())); return 0; }
// Store the point value carried by the star.
BonusScorePickup::BonusScorePickup(Vec p, int n) : Pickup(p, {38, 42}, "items/star", "*", {255, 220, 106}, n) {}
// Return the star's value for the level to add to the score.
int BonusScorePickup::apply(Player&) const { return amount(); }
// Store the number of keys carried by this pickup.
KeyPickup::KeyPickup(Vec p, int n) : Pickup(p, {38, 42}, "items/key", "K", {249, 204, 93}, n) {}
// Add those keys to the player's inventory.
int KeyPickup::apply(Player& p) const { p.collectKeys(amount()); return 0; }

}

// Convert a level-file item ID and amount into a collectible.
std::unique_ptr<Pickup> makePickup(std::string_view id, Vec position, int amount) {
    if (id == "pistachio" || id == "golden")
        return std::make_unique<PistachioPickup>(position, Vec{}, id == "golden");
    if (id == "life") return std::make_unique<LifePickup>(position, amount);
    if (id == "nutella") return std::make_unique<BombPickup>(position, amount);
    if (id == "speed") return std::make_unique<SpeedBoostPickup>(position, amount);
    if (id == "jump") return std::make_unique<JumpBoostPickup>(position, amount);
    if (id == "shield") return std::make_unique<ShieldPickup>(position, amount);
    if (id == "star") return std::make_unique<BonusScorePickup>(position, amount);
    if (id == "key") return std::make_unique<KeyPickup>(position, amount);
    // Match weapon supply IDs to their inventory slots.
    for (int i = 1; i < static_cast<int>(WeaponSlot::Count); ++i) {
        const auto slot = static_cast<WeaponSlot>(i);
        if (weaponSupply(slot).id == id) return std::make_unique<AmmoPickup>(position, amount, slot);
    }
    return {};
}
}

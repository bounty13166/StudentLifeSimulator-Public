#pragma once
#include "actors/Character.hpp"
#include "world/Combat.hpp"
#include <string>
#include <memory>

// Crate

namespace pistachio {
// Store a breakable container's durability, lock and eventual reward.
class Crate final : public GameObject, public CombatTarget {
public:
    Crate(Vec position, std::string loot, int amount, bool locked);
    void update(UpdateContext& context) override;
    void render(Canvas& canvas) const override;
    // Use the crate's body as its damageable area.
    Rect combatBounds() const override { return bounds(); }
    // Classify crates with desserts so player attacks can break them.
    Team team() const override { return Team::Dessert; }
    // Keep the crate active until its durability is exhausted.
    bool alive() const override { return durability_ > 0; }
    bool takeDamage(Damage damage) override;
    // Identify which item to release when the crate opens.
    const std::string& loot() const { return loot_; }
    // Pass the configured quantity to the pickup factory.
    int amount() const { return amount_; }
private:
    std::string loot_;
    int amount_, durability_{30};
    bool locked_;
};
}

// Pickup

namespace pistachio {
class Player;
// Share tossed-loot movement, rendering and collection bookkeeping.
class Pickup : public GameObject {
public:
    ~Pickup() override = default;
    void update(UpdateContext& context) final;
    void render(Canvas& canvas) const final;
    // Report whether the reward has already been applied.
    bool collected() const { return collected_; }
    // Remove uncollected items that fall below the level.
    bool expired() const { return position().y > 900; }
    // Expose the score awarded when the player collected this item.
    int score() const { return score_; }
    // Supply the color used by collection effects.
    Color color() const { return color_; }
protected:
    Pickup(Vec position, Vec size, std::string_view art, std::string_view label, Color color,
           int amount, Vec impulse = {});
    virtual int apply(Player& player) const = 0;
    // Give the concrete item access to its configured reward amount.
    int amount() const { return amount_; }
private:
    std::string_view art_, label_;
    Color color_;
    int amount_, score_{};
    Vec velocity_, recovery_;
    float age_{};
    bool collected_{}, physicsDriven_, settled_{};
};

// Award points and count a collected normal or golden nut.
class PistachioPickup final : public Pickup {
public:
    PistachioPickup(Vec position, Vec impulse = {}, bool golden = false);
private:
    int apply(Player& player) const override;
    bool golden_;
};

std::unique_ptr<Pickup> makePickup(std::string_view id, Vec position, int amount);
}

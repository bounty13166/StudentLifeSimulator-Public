#pragma once
#include "actors/Character.hpp"
#include "actors/Weapons.hpp"
#include "graphics/Animation.hpp"
#include <array>

namespace pistachio {
// Identify the three timed bonuses tracked separately from enemy ailments.
enum class PowerUp { Speed, Jump, Shield, Count };
// Manage player movement, inventory, lives and active effects.
class Player final : public Character {
public:
    explicit Player(Vec spawn);
    // Save input for the next player update.
    void setControls(Controls controls) { controls_ = controls; }
    void update(UpdateContext& context) override;
    void render(Canvas& canvas) const override;
    void obtain(WeaponSlot slot, int ammo);
    void respawn(Vec checkpoint);
    bool takeDamage(Damage damage) override;
    static constexpr int startingLives = 5;
    // Represent each remaining health point as one life.
    int lives() const { return health(); }
    // Restore lives through the character's capped healing rule.
    void restoreLives(int count) { heal(count); }
    bool takeFallDamage();
    // Expose the enemy effect currently applied to the player.
    Ailment ailment() const { return ailment_; }
    // Report the remaining duration for the ailment indicator.
    float ailmentTime() const { return ailmentTime_; }
    void boost(PowerUp type, float seconds);
    // Look up the timer belonging to a particular boost.
    float remaining(PowerUp type) const { return powers_.at(static_cast<std::size_t>(type)); }
    int ammo(WeaponSlot slot) const;
    // Read the nut total for the HUD and stage transitions.
    int pistachios() const { return pistachios_; }
    // Report how many locked crates the player can currently open.
    int keys() const { return keys_; }
    // Count one collected nut regardless of its score value.
    void collectNut() { ++pistachios_; }
    // Restore a stage-entry nut count with a lower bound of zero.
    void restorePistachios(int total) { pistachios_ = std::max(0, total); }
    // Accept only the keys that fit below the inventory limit of 99.
    void collectKeys(int count) { keys_ += std::clamp(count, 0, 99 - keys_); }
    bool useKey();
    // Delay defeat until the death pose has played for 0.94 seconds.
    bool deathFinished() const { return animator_.clip() == "death" && animator_.time() >= .94f; }
    bool unlocked(WeaponSlot slot) const;
    const Weapon& weapon() const;
    // Identify the slot whose weapon will handle attack input.
    WeaponSlot selected() const { return selected_; }
private:
    // Allow the player 0.86 seconds of immunity after an ordinary hit.
    float immunityDuration() const override { return .86f; }
    void updateMovement(UpdateContext& context);
    bool tryAttack(UpdateContext& context);
    std::array<std::unique_ptr<Weapon>, static_cast<std::size_t>(WeaponSlot::Count)> inventory_;
    WeaponSlot selected_{WeaponSlot::Fists};
    Controls controls_{};
    Animator animator_;
    std::array<float, static_cast<std::size_t>(PowerUp::Count)> powers_{};
    int pistachios_{}, keys_{};
    int facing_{1};
    Pose attackPose_{Pose::Punch};
    float age_{}, jumpGrace_{}, jumpBuffer_{}, swing_{};
    Ailment ailment_{Ailment::None};
    float ailmentTime_{}, ailmentCallout_{};
};
}

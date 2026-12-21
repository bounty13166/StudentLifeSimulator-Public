#pragma once
#include "world/Types.hpp"
#include <memory>
#include "actors/Character.hpp"
#include "world/Combat.hpp"
#include <vector>

// Weapon

namespace pistachio {
class CombatPort;
enum class Pose;
// Pass the attack origin, facing direction and combat interface to a weapon.
struct AttackContext { Vec origin; int facing; CombatPort& combat; };

// Share ammunition and cooldown checks while letting each weapon define its attack.
class Weapon {
public:
    virtual ~Weapon() = default;
    // Supply the equipped weapon's HUD label.
    std::string_view name() const { return name_; }
    // Report the ammunition remaining in this weapon.
    int ammo() const { return ammo_; }
    // Treat zero capacity as unlimited ammunition.
    bool unlimited() const { return capacity_ == 0; }
    // Select the pose shown when this weapon fires.
    Pose attackPose() const { return pose_; }
    // Report how long the weapon must wait before attacking again.
    float remainingCooldown() const { return remaining_; }
    void tick(float dt);
    void refill(int amount);
    bool attack(const AttackContext& context);
protected:
    Weapon(std::string_view name, float cooldown, Pose pose, int capacity = 0);
    virtual void perform(const AttackContext& context) const = 0;
private:
    std::string_view name_;
    Pose pose_;
    float cooldown_, remaining_{};
    int capacity_, ammo_{};
};

// Deliver the player's unarmed melee attack.
class Fists final : public Weapon {
public: Fists();
private: void perform(const AttackContext& context) const override;
};
// Deliver the knife's melee strike.
class ButterKnife final : public Weapon {
public: ButterKnife();
private: void perform(const AttackContext& context) const override;
};
// Fire Lotus Gun projectiles.
class LotusGun final : public Weapon {
public: LotusGun();
private: void perform(const AttackContext& context) const override;
};
// Throw explosive bombs.
class NutellaBomb final : public Weapon {
public: NutellaBomb();
private: void perform(const AttackContext& context) const override;
};
// Describe the pickup associated with a weapon slot.
struct WeaponSupply {
    std::string_view id, symbol;
    Color color;
};
const WeaponSupply& weaponSupply(WeaponSlot slot);
std::unique_ptr<Weapon> makeWeapon(WeaponSlot slot);
}

// Projectile

namespace pistachio {
// Track a shot from launch through travel, collision and impact.
class Projectile final : public GameObject {
public:
    explicit Projectile(Shot shot);
    void update(UpdateContext& context) override;
    void render(Canvas& canvas) const override;
    void collide(const std::vector<CombatTarget*>& targets, CombatPort& combat);
    // Signal when the level can remove this shot.
    bool expired() const { return expired_; }
private:
    void impact(CombatPort& combat);
    Shot shot_;
    Rect traveled_{};
    bool expired_{}, hitWall_{};
};
}

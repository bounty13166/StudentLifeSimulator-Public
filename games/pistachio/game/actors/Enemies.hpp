#pragma once
#include "actors/Character.hpp"
#include "world/Loot.hpp"
#include "graphics/Animation.hpp"
#include <memory>

namespace pistachio {
// Share steering, contact damage, death rewards and animation across dessert enemies.
class Enemy : public Character {
public:
    ~Enemy() override = default;
    void update(UpdateContext& context) final;
    void render(Canvas& canvas) const final;
    // Award this many points when the enemy starts its death sequence.
    int points() const { return points_; }
    // Supply the drop range used when spawning the enemy's rewards.
    const Loot& loot() const { return loot_; }
    bool startDeath();
    // Allow removal after the death pose has played for 0.42 seconds.
    bool deathFinished() const { return deathStarted_ && animator_.time() >= .42f; }
    // Treat ordinary enemies as optional for opening the stage exit.
    virtual bool isBoss() const { return false; }
protected:
    Enemy(Vec position, Vec size, int health, int points, int contact, std::string_view art, Loot loot,
          Ailment ailment, float effectSeconds);
    virtual void behave(UpdateContext& context) = 0;
    virtual Damage contactDamage(int away) const;
    Damage withAilment(Damage damage) const;
    // Give enemies a warning hook for telegraphed attacks.
    virtual void drawWarning(Canvas&) const {}
    void drive(float speed, float dt);
    // Keep the attack pose active for at least the requested duration.
    void showAttack(float seconds = .32f) { attackTime_ = std::max(attackTime_, seconds); }
    // Set the direction used by steering and artwork.
    void face(int direction) { facing_ = direction; }
    // Read the direction used to aim the next attack.
    int facing() const { return facing_; }
    float playerDx(const UpdateContext& context) const;
    float playerDy(const UpdateContext& context) const;
    bool safeAhead(const UpdateContext& context) const;
private:
    int points_, contact_;
    std::string_view art_;
    Loot loot_;
    Ailment ailment_;
    float effectSeconds_;
    Animator animator_;
    int facing_{-1};
    float age_{}, contactTimer_{}, attackTime_{};
    bool deathStarted_{};
};

class CombatPort;
// Chase the player on supported ground.
class PistachioJar final : public Enemy {
public: explicit PistachioJar(Vec position);
private: void behave(UpdateContext& context) override;
};
// Hop toward the player after a short delay.
class Ashtota final : public Enemy {
public: explicit Ashtota(Vec position);
private:
    void behave(UpdateContext& context) override;
    float delay_{.35f};
};
// Warn the player before firing an aimed shot.
class Konafa final : public Enemy {
public: explicit Konafa(Vec position);
private:
    void behave(UpdateContext& context) override;
    void drawWarning(Canvas& canvas) const override;
    float countdown_{.85f};
    bool aiming_{};
};
// Cycle through warning, charging and recovery.
class Croissant final : public Enemy {
public: explicit Croissant(Vec position);
private:
    void behave(UpdateContext& context) override;
    void drawWarning(Canvas& canvas) const override;
    enum class Action { Recover, Warn, Charge };
    Action action_{Action::Recover};
    float timer_{.35f};
};
// Fire slowing projectiles and slow the player on contact.
class IceCream final : public Enemy {
public: explicit IceCream(Vec position);
private:
    void behave(UpdateContext& context) override;
    Damage contactDamage(int away) const override;
    float countdown_{.85f};
};
// Absorb part of each hit while pursuing the player.
class DubaiChocolate final : public Enemy {
public: explicit DubaiChocolate(Vec position);
private:
    void behave(UpdateContext& context) override;
    int mitigate(int damage) const override;
};
// Alternate volleys and rushes with a stronger phase at half health.
class KingPistachio final : public Enemy {
public:
    explicit KingPistachio(Vec position);
    // Make the king count toward the stage's boss requirement.
    bool isBoss() const override { return true; }
private:
    void behave(UpdateContext& context) override;
    void drawWarning(Canvas& canvas) const override;
    // Switch to the stronger attack pattern at half health or below.
    bool enraged() const { return health() <= maxHealth() / 2; }
    void volley(CombatPort& combat) const;
    enum class Action { Rest, Warn, Rush };
    Action action_{Action::Rest};
    bool chargingNext_{true};
    float timer_{.65f};
};
std::unique_ptr<Enemy> makeEnemy(std::string_view id, Vec position);
}

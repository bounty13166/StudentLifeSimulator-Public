#include "actors/Weapons.hpp"
#include "world/Combat.hpp"
#include "graphics/Animation.hpp"
#include <array>
#include "world/UpdateContext.hpp"
#include "actors/Character.hpp"
#include "world/Physics.hpp"
#include "graphics/Canvas.hpp"
#include <limits>

// Weapon

namespace pistachio {
namespace {
// Construct a concrete weapon through the common factory interface.
template<class T> std::unique_ptr<Weapon> create() { return std::make_unique<T>(); }
// Pair each weapon constructor with its supply description.
struct WeaponEntry {
    std::unique_ptr<Weapon> (*create)();
    WeaponSupply supply;
};
constexpr std::array entries{
    WeaponEntry{&create<Fists>, {"", "F", {255, 217, 132}}},
    WeaponEntry{&create<ButterKnife>, {"knife", "K", {255, 239, 168}}},
    WeaponEntry{&create<LotusGun>, {"lotus", "L", {255, 191, 90}}},
    WeaponEntry{&create<NutellaBomb>, {"nutella", "N", {255, 136, 110}}}
};
static_assert(entries.size() == static_cast<std::size_t>(WeaponSlot::Count));
// Place a melee hitbox in front of the attacker.
Rect reach(const AttackContext& attack, float length, float height) {
    return {attack.origin.x + (attack.facing > 0 ? 0.f : -length),
            attack.origin.y - height / 2, length, height};
}
}
// Store the attack timing, animation and ammunition capacity.
Weapon::Weapon(std::string_view name, float cooldown, Pose pose, int capacity)
    : name_(name), pose_(pose), cooldown_(cooldown), capacity_(capacity) {}
// Count down the time before the next attack.
void Weapon::tick(float dt) { remaining_ = std::max(0.f, remaining_ - std::max(0.f, dt)); }
// Add ammunition within the weapon's capacity.
void Weapon::refill(int amount) { ammo_ += std::clamp(amount, 0, capacity_ - ammo_); }
// Check cooldown and ammunition before committing an attack.
bool Weapon::attack(const AttackContext& context) {
    if (remaining_ > 0 || (!unlimited() && ammo_ == 0)) return false;
    perform(context);
    remaining_ = cooldown_;
    if (!unlimited()) --ammo_;
    context.combat.cue(Cue::Attack);
    return true;
}
// Set the firing interval and pose for an unarmed punch.
Fists::Fists() : Weapon("Fists", .32f, Pose::Punch) {}
// Set the attack interval and pose for the knife.
ButterKnife::ButterKnife() : Weapon("Butter Knife", .39f, Pose::Knife) {}
// Configure the gun's firing interval and ammunition capacity.
LotusGun::LotusGun() : Weapon("Lotus Gun", .24f, Pose::Gun, 48) {}
// Configure the bomb's throw interval and ammunition capacity.
NutellaBomb::NutellaBomb() : Weapon("Nutella Bomb", .78f, Pose::Throw, 12) {}
// Strike a short area in front of the player.
void Fists::perform(const AttackContext& a) const {
    a.combat.strike(Team::Player, reach(a, 66, 57), {19, {235.f * a.facing, -105}, 0}, {255, 217, 132});
    a.combat.effect(Effect::Punch, a.origin + Vec{36.f * a.facing, 0}, {255, 226, 173});
}
// Slash across the knife's reach.
void ButterKnife::perform(const AttackContext& a) const {
    a.combat.strike(Team::Player, reach(a, 97, 67), {32, {320.f * a.facing, -140}, 0}, {255, 245, 193});
    a.combat.effect(Effect::Slash, a.origin + Vec{48.f * a.facing, 0}, {215, 239, 255}, 44, a.facing);
}
// Launch a gunshot in the player's facing direction.
void LotusGun::perform(const AttackContext& a) const {
    a.combat.launch({a.origin, {890.f * a.facing, 0}, Team::Player,
                     {24, {180.f * a.facing, -55}, 0}, {238, 154, 74}, 1.1f, 12, 0, 0, ShotStyle::Caramel});
    a.combat.effect(Effect::Muzzle, a.origin + Vec{36.f * a.facing, 0}, {255, 199, 88}, 29, a.facing);
}
// Throw an explosive projectile.
void NutellaBomb::perform(const AttackContext& a) const {
    a.combat.launch({a.origin, {500.f * a.facing, -385}, Team::Player,
                     {61, {430, -260}, 0}, {186, 101, 65}, 1.05f, 17, 1150, 138, ShotStyle::Nutella});
}
// Construct the weapon registered for this slot.
std::unique_ptr<Weapon> makeWeapon(WeaponSlot slot) {
    return entries.at(static_cast<std::size_t>(slot)).create();
}
// Look up the supply information shared by pickups and the HUD.
const WeaponSupply& weaponSupply(WeaponSlot slot) { return entries.at(static_cast<std::size_t>(slot)).supply; }
}

// Projectile

namespace pistachio {
namespace {
// Find the first contact along the swept path of a moving rectangle.
float contactTime(Rect from, Vec travel, Rect obstacle) {
    float first = 0, last = 1;
    // Intersect the contact-time intervals from the horizontal and vertical axes.
    const auto axis = [&](float origin, float step, float low, float high) {
        if (step == 0) return origin > low && origin < high;
        float enter = (low - origin) / step;
        float leave = (high - origin) / step;
        if (enter > leave) std::swap(enter, leave);
        first = std::max(first, enter);
        last = std::min(last, leave);
        return first <= last;
    };
    if (!axis(from.x, travel.x, obstacle.x - from.w, obstacle.right()) ||
        !axis(from.y, travel.y, obstacle.y - from.h, obstacle.bottom()))
        return std::numeric_limits<float>::infinity();
    return first;
}
}
// Initialize the projectile from its launch parameters.
Projectile::Projectile(Shot shot)
    : GameObject(shot.position - Vec{shot.size / 2, shot.size / 2}, {shot.size, shot.size}), shot_(shot) {}
// Advance the shot and record the path available for collision checks.
void Projectile::update(UpdateContext& ctx) {
    traveled_ = bounds();
    shot_.velocity.y += shot_.gravity * ctx.dt;
    const auto motion = ctx.physics.move(bounds(), shot_.velocity, ctx.dt, ctx.platforms, ctx.ledges);
    setPosition(motion.position);
    hitWall_ = motion.wall || motion.velocity.y != shot_.velocity.y;
    shot_.life -= ctx.dt;
}
// Trigger the shot's impact effect and any area damage.
void Projectile::impact(CombatPort& combat) {
    const auto center = bounds().center();
    combat.strike(shot_.team, {center.x - shot_.blast, center.y - shot_.blast,
                  shot_.blast * 2, shot_.blast * 2}, shot_.damage, shot_.color, shot_.blast);
    // Play the explosion and chocolate burst for a bomb.
    if (shot_.style == ShotStyle::Nutella) {
        combat.effect(Effect::Chocolate, center, {166, 92, 55}, shot_.blast * .64f);
        combat.cue(Cue::Explosion);
    }
}
// Resolve the first collision along the shot's path.
void Projectile::collide(const std::vector<CombatTarget*>& targets, CombatPort& combat) {
    CombatTarget* hit = nullptr;
    float nearest = 2;
    const Vec travel = position() - Vec{traveled_.x, traveled_.y};
    // Keep the earliest contact with a living target on the opposing team.
    for (auto* target : targets) {
        if (target->team() == shot_.team || !target->alive()) continue;
        const float time = contactTime(traveled_, travel, target->combatBounds());
        if (time < nearest) { hit = target; nearest = time; }
    }
    // Move to the nearest impact and apply direct damage for a nonexplosive shot.
    if (hit) {
        setPosition(Vec{traveled_.x, traveled_.y} + travel * nearest);
        if (shot_.blast == 0) combat.hit(shot_.team, *hit, shot_.damage, shot_.color);
    }
    expired_ = hit || hitWall_ || shot_.life <= 0 || position().y > 920;
    if (expired_ && shot_.blast > 0) impact(combat);
    if (hitWall_ && !hit && shot_.style == ShotStyle::Caramel)
        combat.effect(Effect::Impact, bounds().center(), shot_.color);
}
// Draw the projectile using its shot style.
void Projectile::render(Canvas& canvas) const {
    const auto b = bounds();
    const auto c = b.center();
    const auto tail = static_cast<float>(direction(shot_.velocity.x));
    if (shot_.style == ShotStyle::Nutella &&
        canvas.sprite("items/bomb", {c.x - 17, c.y - 19, 34, 38}, 0, false, false)) return;
    // Draw the trail behind a caramel shot.
    if (shot_.style == ShotStyle::Caramel) {
        for (int i = 1; i <= 5; ++i)
            canvas.box({c.x - tail * i * 8 - 3, c.y - 2, 6.f, 4.f},
                       {197, 101, 45, static_cast<std::uint8_t>(230 - i * 37)});
        canvas.disc(c, b.w * .67f, {215, 124, 51});
        canvas.disc({c.x + tail * 3, c.y - 2}, b.w * .33f, {255, 221, 151});
        return;
    }
    canvas.disc({c.x - 13 * tail, c.y}, b.w * .40f, {shot_.color.r, shot_.color.g, shot_.color.b, 120});
    canvas.disc(c, b.w * .71f, shot_.color);
    canvas.disc({c.x - 2, c.y - 2}, b.w * .22f, {255, 247, 194});
}
}

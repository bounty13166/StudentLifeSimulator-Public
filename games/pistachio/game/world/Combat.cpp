#include "world/Combat.hpp"
#include <utility>

namespace pistachio {
// Prepare combat effects for the next simulation step.
void Combat::beginStep(float dt) {
    particles_.update(dt);
}
// Queue an attack area for resolution against opposing targets.
void Combat::strike(Team source, Rect area, Damage damage, Color color, float radius) {
    hitboxes_.push_back({source, area, damage, color, radius});
}
// Apply a hit and emit feedback when the target accepts damage.
void Combat::hit(Team source, CombatTarget& target, Damage damage, Color color) {
    if (target.team() == source || !target.takeDamage(damage)) return;
    cue(Cue::Hit);
    if (target.team() == Team::Player && damage.ailment != Ailment::None)
        cue(ailmentInfo(damage.ailment).sound);
    particles_.emitEffect(Effect::Impact, target.combatBounds().center(), color);
}
// Queue a projectile for the level to create.
void Combat::launch(Shot shot) { shots_.push_back(shot); }
// Queue an audio cue for playback.
void Combat::cue(Cue sound) { cues_.push_back(sound); }
// Spawn the requested particle effect.
void Combat::effect(Effect fx, Vec center, Color color, float size, int facing) {
    particles_.emitEffect(fx, center, color, size, facing);
}
// Resolve queued attack areas against eligible targets.
void Combat::resolve(const std::vector<CombatTarget*>& targets) {
    for (const auto& hitbox : hitboxes_) {
        for (CombatTarget* target : targets) {
            const auto bounds = target->combatBounds();
            if (!bounds.overlaps(hitbox.area)) continue;
            auto damage = hitbox.damage;
            // For a blast, check the nearest point on the target and push it away from the center.
            if (hitbox.radius > 0) {
                const auto center = hitbox.area.center();
                const auto dx = std::clamp(center.x, bounds.x, bounds.right()) - center.x;
                const auto dy = std::clamp(center.y, bounds.y, bounds.bottom()) - center.y;
                if (dx * dx + dy * dy > hitbox.radius * hitbox.radius) continue;
                damage.impulse.x = std::abs(damage.impulse.x) *
                    static_cast<float>(direction(bounds.center().x - center.x));
            }
            hit(hitbox.team, *target, damage, hitbox.color);
        }
    }
    hitboxes_.clear();
}
// Transfer newly launched shots to the level.
std::vector<Shot> Combat::takeShots() { return std::exchange(shots_, {}); }
// Transfer pending sounds to the caller.
std::vector<Cue> Combat::takeCues() { return std::exchange(cues_, {}); }
}

#include "world/Level.hpp"
#include "world/UpdateContext.hpp"
#include "actors/Enemies.hpp"
#include "actors/Items.hpp"
#include "graphics/Canvas.hpp"
#include "graphics/HUD.hpp"
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace pistachio {
// Load the stage and place a returning or newly equipped player at its spawn.
Level::Level(const std::filesystem::path& directory, int stage, int incomingScore,
             std::unique_ptr<Player> traveler, int incomingPistachios)
    : stage_(stage), score_(incomingScore), player_(std::move(traveler)),
      lootRandom_(19351u + static_cast<unsigned>(stage)) {
    if (stage < 1 || stage > stageCount) throw std::invalid_argument("Unknown stage");
    // Pair each stage title with its scenery palette.
    struct StageInfo { const char* name; District district; };
    static constexpr std::array<StageInfo, stageCount> stages{{
        {"Pistachio Invasion", District::Street},
        {"Ashtota Alley", District::Shop},
        {"Frost Market", District::Street},
        {"Chocolate Works", District::Shop},
        {"Royal Pistachio Palace", District::Factory},
    }};
    const auto& info = stages[stage - 1];
    name_ = info.name;
    district_ = info.district;
    load(directory / (std::to_string(stage) + ".level"));
    // Restore a traveling player at the new stage entrance.
    if (player_) {
        player_->respawn(spawn_);
        player_->restoreLives(1);
    } else {
        player_ = std::make_unique<Player>(spawn_);
        player_->restorePistachios(incomingPistachios);
        // Give a fresh player the weapons expected at later stages.
        if (stage >= 2) {
            player_->obtain(WeaponSlot::Knife, 0);
            player_->obtain(WeaponSlot::Gun, 14);
        }
        if (stage >= 3) player_->obtain(WeaponSlot::Bomb, 3);
    }
    restart_ = spawn_;
    camera_.snap(player_->bounds().center().x, width_);
}
// Read and validate the stage before closing its outer edges with walls.
void Level::load(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open " + path.string());
    std::string line;
    int lineNumber = 0;
    bool hasSpawn = false;
    // Parse one entry at a time so malformed data can be reported by line number.
    while (std::getline(file, line)) {
        ++lineNumber;
        std::istringstream row(line);
        std::string kind;
        if (!(row >> kind) || kind.front() == '#') continue;
        std::string extra;
        if (!readEntry(row, kind) || (row >> extra && extra.front() != '#'))
            throw std::runtime_error(path.string() + ":" + std::to_string(lineNumber) + " invalid level entry");
        if (kind == "spawn") hasSpawn = true;
    }
    if (!hasSpawn || width_ == 0 || exit_.w == 0 || tiles_.solids().empty() || (stage_ == stageCount && !requiresBoss_))
        throw std::runtime_error("Incomplete level: " + path.string());
    tiles_.addSolid({-40, 0, 40, 800});
    tiles_.addSolid({width_, 0, 40, 800});
}

// Decode a stage record into terrain, a spawn point or an actor.
bool Level::readEntry(std::istream& row, std::string_view kind) {
    if (kind == "width") return (row >> width_) && width_ >= viewWidth;
    if (kind == "spawn") return static_cast<bool>(row >> spawn_.x >> spawn_.y);
    // Save an inactive checkpoint at the supplied position.
    if (kind == "checkpoint") {
        Vec point;
        if (!(row >> point.x >> point.y)) return false;
        checkpoints_.push_back({point, false});
        return true;
    }
    // Require positive dimensions for rectangular level geometry.
    if (kind == "platform" || kind == "ledge" || kind == "hazard" || kind == "exit") {
        Rect area;
        if (!(row >> area.x >> area.y >> area.w >> area.h) || !(area.w > 0 && area.h > 0)) return false;
        if (kind == "platform") tiles_.addSolid(area);
        else if (kind == "ledge") tiles_.addLedge(area);
        else if (kind == "hazard") tiles_.addHazard(area);
        else exit_ = area;
        return true;
    }

    const bool isCrate = kind == "crate" || kind == "locked_crate";
    if (kind != "enemy" && kind != "pickup" && !isCrate) return false;
    std::string id;
    Vec point;
    if (!(row >> id >> point.x >> point.y)) return false;
    // Record whether defeating a boss is required to open the exit.
    if (kind == "enemy") {
        auto enemy = makeEnemy(id, point);
        if (!enemy) return false;
        requiresBoss_ = requiresBoss_ || enemy->isBoss();
        enemies_.push_back(std::move(enemy));
        return true;
    }

    int amount{};
    if (!(row >> amount) || amount < 0) return false;
    auto pickup = makePickup(id, point, amount);
    if (!pickup) return false;
    // Store a crate's contents until it breaks.
    if (isCrate) {
        crates_.push_back(std::make_unique<Crate>(point, id, amount, kind == "locked_crate"));
    } else {
        pickups_.push_back(std::move(pickup));
    }
    return true;
}
// Find the first boss still alive in the level.
const Enemy* Level::boss() const {
    for (const auto& enemy : enemies_) if (enemy->isBoss() && enemy->alive()) return enemy.get();
    return nullptr;
}
// Unlock the exit once any required boss has been defeated.
bool Level::exitOpen() const { return !requiresBoss_ || !boss(); }
// Activate newly touched checkpoints and update the respawn point.
void Level::reachCheckpoints() {
    for (auto& marker : checkpoints_) {
        const auto p = marker.position;
        if (marker.reached || !player_->bounds().overlaps({p.x - 31, p.y - 95, 105, 167})) continue;
        marker.reached = true;
        restart_ = p;
        player_->restoreLives(1);
        combat_.cue(Cue::Checkpoint);
        notice_ = 2.4f;
        checkpointNotice_ = true;
    }
}
// Find a nearby surface where dropped rewards can be reached.
Vec Level::lootOrigin(Rect body) const {
    const auto center = body.center();
    Vec best{restart_.x + 21, restart_.y + 38};
    float cost = width_ + 1500;
    // Rank candidate surfaces by horizontal and vertical distance.
    const auto consider = [&](Rect solid) {
        if (solid.x < 0 || solid.x >= width_ || solid.w < 36) return;
        const auto x = std::clamp(center.x, solid.x + 17, solid.right() - 17);
        const float distance = std::abs(center.x - x) * 2 + std::abs(body.bottom() - solid.y) +
                               (solid.y < center.y && body.y < 800 ? 960.f : 0.f);
        if (distance >= cost) return;
        cost = distance;
        best = {x, std::clamp(body.bottom(), 30.f, solid.y)};
    };
    for (const auto solid : tiles_.solids()) consider(solid);
    for (const auto ledge : tiles_.ledges()) consider(ledge);
    return best;
}
// Award defeat and collection rewards before removing spent actors.
void Level::retireEntities() {
    // Start each defeated enemy's rewards once, even across animation frames.
    for (const auto& enemy : enemies_) {
        if ((enemy->alive() && enemy->position().y < 920) || !enemy->startDeath()) continue;
        score_ += enemy->points();
        combat_.cue(Cue::Defeat);
        combat_.effect(Effect::Impact, enemy->bounds().center(), {221, 225, 119});
        combat_.particles().score(enemy->bounds().center(), enemy->points(), {252, 212, 126});
        auto loot = enemy->loot().drop(lootOrigin(enemy->bounds()), lootRandom_);
        for (auto& nut : loot) pickups_.push_back(std::move(nut));
        // Announce the boss defeat and open the way to the exit.
        if (enemy->isBoss()) {
            combat_.cue(Cue::Clear);
            notice_ = 3;
            checkpointNotice_ = false;
        }
    }
    // Remove enemies once their death animation finishes or they fall out of bounds.
    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(), [](const auto& enemy) {
        return enemy->deathFinished() || enemy->position().y >= 920;
    }), enemies_.end());
    // Release the configured pickup when a crate breaks.
    crates_.erase(std::remove_if(crates_.begin(), crates_.end(), [this](const auto& crate) {
        if (crate->alive()) return false;
        combat_.effect(Effect::Crate, crate->bounds().center(), {214, 149, 86});
        combat_.cue(Cue::Hit);
        if (auto item = makePickup(crate->loot(), crate->position(), crate->amount()))
            pickups_.push_back(std::move(item));
        return true;
    }), crates_.end());
    // Add a collected item's score before removing it.
    pickups_.erase(std::remove_if(pickups_.begin(), pickups_.end(), [this](const auto& pickup) {
        if (pickup->collected()) {
            score_ += pickup->score();
            combat_.effect(Effect::Collect, pickup->bounds().center(), pickup->color());
            combat_.particles().score(pickup->bounds().center(), pickup->score(), pickup->color());
        }
        return pickup->collected() || pickup->expired();
    }), pickups_.end());
    // Discard projectiles whose flight has ended.
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(), [](const auto& projectile) {
        return projectile->expired();
    }), projectiles_.end());
}
// Move actors and check whether the player struck a crate from below.
void Level::updateActors(UpdateContext& ctx) {
    const Rect beforeMove = player_->bounds();
    player_->update(ctx);
    reachCheckpoints();
    for (auto& pickup : pickups_) pickup->update(ctx);
    for (auto& enemy : enemies_) enemy->update(ctx);
    // Test crates after movement so an upward impact can be detected.
    for (auto& crate : crates_) {
        crate->update(ctx);
        const auto body = player_->bounds();
        const auto box = crate->bounds();
        // Detect a crate hit by comparing the player's position before and after moving.
        if (beforeMove.y >= box.bottom() && body.y < box.bottom() &&
            body.right() > box.x && body.x < box.right())
            combat_.hit(Team::Player, *crate, {32, {}, 0}, {255, 204, 121});
    }
}
// Resolve hits against the current actors before creating newly fired shots.
void Level::resolveCombat(UpdateContext& ctx) {
    // These borrowed pointers stay valid through hit resolution. Erasure happens afterward.
    std::vector<CombatTarget*> targets;
    targets.reserve(enemies_.size() + crates_.size() + 1);
    targets.push_back(player_.get());
    for (auto& enemy : enemies_) if (enemy->alive()) targets.push_back(enemy.get());
    for (auto& crate : crates_) if (crate->alive()) targets.push_back(crate.get());
    // Move existing shots before testing their swept paths against targets.
    for (auto& projectile : projectiles_) {
        projectile->update(ctx);
        projectile->collide(targets, combat_);
    }
    // Queue one hazard hit when a vulnerable player overlaps dangerous terrain.
    for (const Rect hazard : tiles_.hazards()) {
        if (!player_->bounds().overlaps(hazard) || player_->invulnerable()) continue;
        combat_.strike(Team::Dessert, hazard, {21, {-direction(player_->velocity().x) * 305.f, -540}, 0},
                       {255, 105, 115});
        break;
    }
    combat_.resolve(targets);
    const auto shots = combat_.takeShots();
    for (const auto& shot : shots) projectiles_.push_back(std::make_unique<Projectile>(shot));
}
// Advance one bounded time step and return the stage outcome.
LevelStatus Level::update(Controls input, float dt) {
    dt = std::clamp(dt, 0.f, 1.f / 30);
    age_ += dt;
    intro_ = std::max(0.f, intro_ - dt);
    notice_ = std::max(0.f, notice_ - dt);
    combat_.beginStep(dt);
    UpdateContext ctx{dt, physics_, tiles_.solids(), combat_, *player_, &tiles_.ledges()};
    // Finish the death animation before reporting defeat.
    if (!player_->alive()) {
        player_->update(ctx);
        camera_.tickShake(dt);
        return player_->deathFinished() ? LevelStatus::Defeated : LevelStatus::Playing;
    }

    player_->setControls(input);
    updateActors(ctx);
    resolveCombat(ctx);
    retireEntities();

    // Apply fall damage and return surviving players to the active checkpoint.
    if (player_->alive() && player_->position().y > 800) {
        if (player_->takeFallDamage()) combat_.cue(Cue::Fall);
        if (player_->alive()) {
            player_->respawn(restart_);
            camera_.snap(player_->bounds().center().x, width_);
        }
    }
    // Start the death shake and display the first frame before reporting defeat.
    if (!player_->alive()) {
        camera_.startDeathShake();
        player_->update(ctx);
        camera_.tickShake(dt);
        return LevelStatus::Playing;
    }
    camera_.update(player_->bounds().center().x, player_->velocity().x * .23f, width_, dt);
    if (exitOpen() && exit_.overlaps(player_->bounds())) return LevelStatus::Cleared;
    return LevelStatus::Playing;
}
// Draw scenery relative to the camera's horizontal offset.
void Level::renderBackground(Canvas& canvas) const { background_.render(canvas, district_, camera_.left(), age_); }
// Draw visible terrain and actors before overlaying combat effects.
void Level::renderWorld(Canvas& canvas) const {
    const Rect visible{camera_.left() - 100, -200, viewWidth + 200, 1100};
    tiles_.render(canvas, district_, visible, width_);
    const auto door = exit_;
    const Color exitColor = exitOpen() ? Color{160, 248, 174} : Color{249, 114, 116};
    // Draw a colored exit doorway when its sprite is unavailable.
    if (!canvas.sprite("tiles/exit", door, 0, false, !exitOpen())) {
        canvas.box({door.x - 9, door.y - 10, door.w + 18, door.h + 10}, {44, 35, 62});
        canvas.box(door, exitColor);
        canvas.box({door.x + 9, door.y + 12, door.w - 18, door.h - 12}, {26, 33, 53});
    }
    canvas.text({door.x - (exitOpen() ? 0.f : 13.f), door.y - 34}, exitOpen() ? "EXIT >" : "LOCKED", 20, exitColor);
    // Draw each checkpoint with a visual distinction for activated markers.
    for (const auto& marker : checkpoints_) {
        const auto p = marker.position;
        if (marker.reached) canvas.disc(p + Vec{30, -24}, 37, {207, 241, 107, 70});
        if (canvas.sprite("items/checkpoint", {p.x, p.y - 37, 63, 99}, 0, false, false)) continue;
        canvas.box({p.x + 8, p.y - 52, 6, 111}, {53, 44, 66});
        const Color flag = marker.reached ? Color{190, 247, 124} : Color{253, 190, 102};
        canvas.polygon({{p.x + 14, p.y - 52}, {p.x + 71, p.y - 42}, {p.x + 14, p.y - 22}}, flag);
    }
    // Cull actors outside the expanded camera rectangle.
    for (const auto& crate : crates_) if (crate->bounds().overlaps(visible)) crate->render(canvas);
    for (const auto& pickup : pickups_) if (pickup->bounds().overlaps(visible)) pickup->render(canvas);
    for (const auto& enemy : enemies_) if (enemy->bounds().overlaps(visible)) enemy->render(canvas);
    for (const auto& projectile : projectiles_) if (projectile->bounds().overlaps(visible)) projectile->render(canvas);
    player_->render(canvas);
    combat_.particles().render(canvas);
}
// Draw the death flash and the player's status display.
void Level::renderHUD(Canvas& canvas) const {
    const auto intensity = camera_.deathFlash();
    // Tint the edges of the screen in proportion to the remaining death flash.
    if (intensity > 0) {
        const Color color{211, 41, 58, static_cast<std::uint8_t>(intensity * 98)};
        canvas.box({-15, -15, viewWidth + 30, 24}, color);
        canvas.box({-15, viewHeight - 9, viewWidth + 30, 24}, color);
        canvas.box({-15, 9, 24, viewHeight - 18}, color);
        canvas.box({viewWidth - 9, 9, 24, viewHeight - 18}, color);
    }
    HUD{}.render(canvas, *this, intro_, notice_, checkpointNotice_);
}
}

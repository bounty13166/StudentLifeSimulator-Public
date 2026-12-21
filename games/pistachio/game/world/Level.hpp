#pragma once
#include "actors/Items.hpp"
#include "actors/Player.hpp"
#include "actors/Weapons.hpp"
#include "actors/Enemies.hpp"
#include "graphics/SceneEffects.hpp"
#include "world/Physics.hpp"
#include "graphics/Art.hpp"
#include <filesystem>
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

namespace pistachio {
// Report whether play continues or the player cleared or lost the stage.
enum class LevelStatus { Playing, Defeated, Cleared };
// Own the stage geometry, actors, combat and camera for one level.
class Level {
public:
    Level(const std::filesystem::path& directory, int stage, int incomingScore = 0,
          std::unique_ptr<Player> traveler = {}, int incomingPistachios = 0);
    LevelStatus update(Controls controls, float dt);
    void renderBackground(Canvas& canvas) const;
    void renderWorld(Canvas& canvas) const;
    void renderHUD(Canvas& canvas) const;
    // Transfer ownership of the surviving player into the next stage.
    std::unique_ptr<Player> takePlayer() { return std::move(player_); }
    // Drain the combat sound queue for playback.
    std::vector<Cue> takeCues() { return combat_.takeCues(); }
    // Expose the player for status displays and camera queries.
    const Player& player() const { return *player_; }
    const Enemy* boss() const;
    bool exitOpen() const;
    // Report accumulated points including the incoming stage score.
    int score() const { return score_; }
    // Identify the stage currently being played.
    int stage() const { return stage_; }
    // Measure horizontal progress from spawn to exit as a fraction from zero to one.
    float progress() const { return std::clamp((player_->position().x - spawn_.x) / std::max(1.f, exit_.x - spawn_.x), 0.f, 1.f); }
    // Supply the scroll position used to draw the world.
    float cameraLeft() const { return camera_.left(); }
    // Supply the camera offset used during the death animation.
    Vec screenShake() const { return camera_.shakeOffset(); }
    // Supply the stage title for introductions and menus.
    std::string_view name() const { return name_; }
    static constexpr int stageCount = 5;
private:
    // Keep the checkpoint's spawn position and activation state together.
    struct Checkpoint { Vec position; bool reached{}; };
    void load(const std::filesystem::path& path);
    bool readEntry(std::istream& row, std::string_view kind);
    void reachCheckpoints();
    void updateActors(UpdateContext& context);
    void resolveCombat(UpdateContext& context);
    void retireEntities();
    Vec lootOrigin(Rect body) const;
    int stage_, score_;
    std::string name_;
    District district_{District::Street};
    float width_{}, age_{}, intro_{3.0f}, notice_{};
    Vec spawn_{}, restart_{};
    Rect exit_{};
    bool requiresBoss_{}, checkpointNotice_{};
    TileMap tiles_;
    Background background_;
    std::vector<Checkpoint> checkpoints_;
    std::unique_ptr<Player> player_;
    std::vector<std::unique_ptr<Enemy>> enemies_;
    std::vector<std::unique_ptr<Pickup>> pickups_;
    std::vector<std::unique_ptr<Crate>> crates_;
    std::vector<std::unique_ptr<Projectile>> projectiles_;
    Physics physics_;
    Combat combat_;
    Camera camera_;
    std::mt19937 lootRandom_;
};
}

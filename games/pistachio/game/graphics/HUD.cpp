#include "graphics/HUD.hpp"
#include "world/Level.hpp"
#include "graphics/Canvas.hpp"
#include <cmath>
#include <array>
#include <string>

namespace pistachio {
// Draw player status, stage progress and time-limited notices above the playfield.
void HUD::render(Canvas& c, const Level& level, float intro, float notice, bool checkpointNotice) const {
    constexpr Color dark{31, 27, 52, 231}, white{255, 238, 205}, green{190, 235, 124}, orange{255, 184, 103};
    const auto& player = level.player();
    c.box({20, 20, 275, 83}, dark);
    c.box({20, 20, 5, 83}, green);
    c.text({38, 33}, "LIVES", 18, green);
    c.text({215, 34}, std::to_string(player.lives()) + " / " + std::to_string(Player::startingLives), 16, white);
    // Draw a full or empty heart for each possible life.
    const auto drawHeart = [&](float x, bool full) {
        if (c.sprite(full ? "items/health" : "items/max_health", {x, 60, 31, 31}, 0, false, false)) return;
        c.polygon({{x, 66}, {x + 8, 60}, {x + 15, 66}, {x + 23, 60}, {x + 31, 66}, {x + 15, 91}},
                  full ? Color{246, 97, 114} : Color{95, 59, 85});
    };
    for (int i = 0; i < Player::startingLives; ++i) drawHeart(38.f + i * 44.f, i < player.lives());
    static constexpr std::array<std::string_view, 3> powerNames{"SPEED", "JUMP", "SHIELD"};
    float powerY = 114.f;
    // Show the active ailment and its remaining duration.
    if (player.ailment() != Ailment::None) {
        const auto& effect = ailmentInfo(player.ailment());
        c.box({20, powerY - 2, 252, 34}, dark);
        c.box({20, powerY - 2, 4, 34}, effect.color);
        c.text({32, powerY + 4}, effect.label, 19, effect.color);
        c.box({33, powerY + 26, 225.f * std::min(1.f, player.ailmentTime() / 1.75f), 2}, effect.color);
        powerY += 39;
    }
    // List only power-ups whose timers are still running.
    for (std::size_t i = 0; i < powerNames.size(); ++i) {
        const auto seconds = player.remaining(static_cast<PowerUp>(i));
        if (seconds <= 0) continue;
        c.box({20, powerY - 2, 147, 22}, dark);
        c.text({32, powerY + 3}, std::string(powerNames[i]) + " " + std::to_string(static_cast<int>(std::ceil(seconds))) + "S",
               14, green);
        powerY += 25;
    }

    c.box({940, 20, 320, 154}, dark);
    c.box({1255, 20, 5, 154}, orange);
    c.text({957, 33}, player.weapon().name(), 21, orange);
    const auto ammo = player.weapon().unlimited() ? std::string("INF") : std::to_string(player.weapon().ammo());
    c.text({1158, 36}, "AMMO " + ammo, 14, white);
    constexpr int slotCount = static_cast<int>(WeaponSlot::Count);
    constexpr float slotWidth = 288.f / slotCount;
    // Distinguish the equipped weapon from available and locked slots.
    for (int i = 0; i < slotCount; ++i) {
        const float x = 957 + slotWidth * i;
        const auto slot = static_cast<WeaponSlot>(i);
        const auto color = slot == player.selected() ? orange : Color{77, 68, 96};
        c.box({x, 67, slotWidth - 4, 28}, color);
        const auto label = std::to_string(i + 1) + (slotWidth >= 45 ? " " + std::string(weaponSupply(slot).symbol) : "");
        c.text({x + 6, 74}, label, 14,
            slot == player.selected() ? dark : player.unlocked(slot) ? white : Color{145, 132, 159});
    }
    c.text({957, 106}, "STAGE " + std::to_string(level.stage()) + "/" + std::to_string(Level::stageCount), 14, green);
    c.box({516, 20, 248, 62}, dark);
    c.box({516, 20, 248, 4}, orange);
    c.text({531, 43}, "SCORE", 17, orange);
    std::string points = std::to_string(level.score());
    if (points.size() < 6) points.insert(0, 6 - points.size(), '0');
    c.text({608, 38}, points, 27, white);
    c.sprite("items/bomb", {954, 123, 17, 20}, 0, false, false);
    c.text({975, 127}, "BOMBS " + std::to_string(player.ammo(WeaponSlot::Bomb)), 14, white);
    c.sprite("items/pistachio", {1080, 123, 17, 19}, 0, false, false);
    c.text({1103, 127}, "NUTS " + std::to_string(player.pistachios()), 14, green);
    if (player.keys() > 0) c.text({1195, 127}, "K " + std::to_string(player.keys()), 14, orange);
    c.box({956, 154, 289, 7}, {77, 68, 96});
    c.box({956, 154, 289.f * level.progress(), 7}, green);

    // Reveal the boss health bar when the player approaches.
    if (const auto* boss = level.boss(); boss && std::abs(boss->position().x - player.position().x) < 1030) {
        c.box({390, 91, 500, 52}, dark);
        c.text({409, 99}, "KING PISTACHIO", 16, white);
        c.text({785, 99}, boss->health() <= boss->maxHealth() / 2 ? "PHASE 2" : "PHASE 1", 14, orange);
        c.box({410, 123, 460, 10}, {79, 64, 93});
        c.box({410, 123, 460.f * boss->health() / boss->maxHealth(), 10},
              boss->health() <= boss->maxHealth() / 2 ? Color{250, 106, 100} : green);
    }
    // Display the stage introduction or the more recent checkpoint or victory notice.
    if (intro > 0 || notice > 0) {
        c.box({352, 147, 576, 87}, dark);
        c.box({352, 147, 576, 4}, orange);
        if (notice > 0) {
            c.text({376, 166}, checkpointNotice ? "CHECKPOINT SAVED" : "KING PISTACHIO DEFEATED", 26, green);
            c.text({377, 203}, checkpointNotice ? "Falls return you here" : "The factory exit is open", 16, white);
        } else {
            c.text({376, 165}, level.name(), 29, green);
            c.text({377, 203}, "Reach the exit  >", 16, white);
        }
    }
}
}

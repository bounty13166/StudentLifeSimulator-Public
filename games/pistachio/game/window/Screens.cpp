#include "window/Screens.hpp"
#include "graphics/Canvas.hpp"
#include "world/Level.hpp"
#include <cmath>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace pistachio {
namespace {
// Share menu button layout, selection and activation across screens.
class MenuOptions {
public:
    // Copy the menu labels in their on-screen order.
    explicit MenuOptions(std::initializer_list<std::string_view> labels) : labels_(labels) {}
    std::optional<std::size_t> handle(const StateInput& input);
    void render(Canvas& canvas) const;
private:
    Rect button(std::size_t row) const;
    std::vector<std::string_view> labels_;
    std::size_t selected_{};
};
// Present the title screen and its start and quit choices.
class MenuState final : public GameState {
public:
    void handle(const StateInput& input, StateStack& game) override;
    void update(float dt, Controls, StateStack& game) override;
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Start escape", "Quit"};
    float age_{};
};
// Own and advance the active platforming stage.
class PlayState final : public GameState {
public:
    PlayState(const std::filesystem::path& path, int stage = 1, int score = 0,
              std::unique_ptr<Player> traveler = {}, int incomingPistachios = 0);
    void handle(const StateInput& input, StateStack& game) override;
    void update(float dt, Controls, StateStack& game) override;
    void render(SceneCanvas& surface) const override;
private:
    int entryScore_, entryPistachios_;
    Level level_;
};
// Present pause choices while retaining the stage's entry values for a restart.
class PauseState final : public GameState {
public:
    // Remember the stage-entry values needed to restart from pause.
    PauseState(int stage, int entryScore, int entryPistachios)
        : stage_(stage), entryScore_(entryScore), entryPistachios_(entryPistachios) {}
    void handle(const StateInput& input, StateStack& game) override;
    // Keep the paused overlay static between input events.
    void update(float, Controls, StateStack&) override {}
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Resume", "Restart stage", "Main menu"};
    int stage_, entryScore_, entryPistachios_;
};
// Present retry and menu choices after defeat.
class GameOverState final : public GameState {
public:
    // Retain the final score for display and entry values for retries.
    GameOverState(int stage, int entryScore, int score, int entryPistachios)
        : stage_(stage), entryScore_(entryScore), score_(score), entryPistachios_(entryPistachios) {}
    void handle(const StateInput& input, StateStack& game) override;
    // Keep the defeat screen static while waiting for a choice.
    void update(float, Controls, StateStack&) override {}
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Retry stage", "Main menu"};
    int stage_, entryScore_, score_, entryPistachios_;
};
// Display the final score and nut count after the campaign.
class VictoryState final : public GameState {
public:
    // Keep the campaign's final score and nut total for display.
    VictoryState(int score, int nuts) : score_(score), nuts_(nuts) {}
    void handle(const StateInput& input, StateStack& game) override;
    // Advance the victory screen's animation time.
    void update(float dt, Controls, StateStack&) override { age_ += dt; }
    void render(SceneCanvas& surface) const override;
private:
    MenuOptions options_{"Replay from stage 1", "Main menu", "Quit"};
    int score_, nuts_;
    float age_{};
};
}

// Open the title screen with the configured level directory.
StateStack::StateStack(std::filesystem::path levels) : levels_(std::move(levels)) {
    states_.push_back(std::make_unique<MenuState>());
}
// Deliver input to the top screen before applying its requested transition.
bool StateStack::handle(const StateInput& input) {
    if (closed_) return false;
    states_.back()->handle(input, *this);
    return applyChange();
}
// Update only the top screen and then apply its requested transition.
bool StateStack::update(float dt, Controls controls) {
    if (closed_) return false;
    states_.back()->update(dt, controls, *this);
    return applyChange();
}
// Render from the bottom of the stack so overlays appear above play.
void StateStack::render(SceneCanvas& canvas) const {
    for (const auto& state : states_) state->render(canvas);
}
// Schedule a replacement for the entire screen stack.
void StateStack::replace(std::unique_ptr<GameState> state) {
    next_ = std::move(state);
    change_ = Change::Replace;
}
// Schedule a new screen above the current one.
void StateStack::overlay(std::unique_ptr<GameState> state) {
    next_ = std::move(state);
    change_ = Change::Overlay;
}
// Schedule removal of the top overlay.
void StateStack::dismiss() { change_ = Change::Dismiss; }
// Request that the game close after the current callback.
void StateStack::quit() { change_ = Change::Quit; }
// Transfer pending sound cues to the game widget.
std::vector<Cue> StateStack::takeSounds() { return std::exchange(sounds_, {}); }
// Commit the single pending transition.
bool StateStack::applyChange() {
    // Apply transitions after the current screen finishes its callback.
    switch (std::exchange(change_, Change::None)) {
        case Change::None:
            return false;
        case Change::Replace:
            states_.clear();
            states_.push_back(std::move(next_));
            break;
        case Change::Overlay:
            states_.push_back(std::move(next_));
            break;
        case Change::Dismiss:
            if (states_.size() > 1) states_.pop_back();
            break;
        case Change::Quit:
            closed_ = true;
            break;
    }
    return true;
}

namespace {
constexpr Color night{30, 25, 52}, ivory{255, 240, 205}, neon{218, 244, 125}, gold{255, 187, 102};
// Paint the shared overlay panel, title and caption.
void panel(SceneCanvas& c, std::string_view title, std::string_view caption, Color accent) {
    c.screen();
    c.box({0, 0, viewWidth, viewHeight}, {20, 16, 37, 181});
    c.box({312, 127, 656, 448}, night);
    c.box({312, 127, 656, 7}, accent);
    c.text({348, 173}, title, 42, accent);
    c.text({350, 244}, caption, 20, ivory);
}
// Create a play screen with the chosen stage and starting resources.
void start(StateStack& game, int stage = 1, int score = 0, int nuts = 0) {
    game.replace(std::make_unique<PlayState>(game.levels(), stage, score, nullptr, nuts));
}
// Replace the current screens with the title menu.
void menu(StateStack& game) { game.replace(std::make_unique<MenuState>()); }
}
// Compute a menu row's clickable rectangle.
Rect MenuOptions::button(std::size_t row) const { return {349, 310 + static_cast<float>(row) * 68, 358, 50}; }
// Turn keyboard or mouse selection into an activated menu row.
std::optional<std::size_t> MenuOptions::handle(const StateInput& input) {
    if (input.action == Action::Up) selected_ = (selected_ + labels_.size() - 1) % labels_.size();
    if (input.action == Action::Down) selected_ = (selected_ + 1) % labels_.size();
    if (input.action == Action::Confirm) return selected_;
    // Hit-test the pointer against the menu rows.
    if (input.action == Action::Click) {
        for (std::size_t i = 0; i < labels_.size(); ++i) {
            const auto b = button(i);
            if (b.overlaps({input.cursor.x, input.cursor.y, 1, 1})) return i;
        }
    }
    return {};
}
// Draw each menu choice and its current selection state.
void MenuOptions::render(Canvas& c) const {
    // Highlight the selected row as the menu is drawn.
    for (std::size_t i = 0; i < labels_.size(); ++i) {
        const auto b = button(i);
        const bool selected = i == selected_;
        c.box({b.x + 4, b.y + 5, b.w, b.h}, {17, 18, 36});
        c.box(b, selected ? neon : Color{67, 55, 85});
        if (selected) c.text({b.x + 15, b.y + 15}, ">", 21, night);
        c.text({b.x + 44, b.y + 15}, labels_[i], 21, selected ? night : ivory);
    }
}
// Respond to the title screen's start and quit actions.
void MenuState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel) { game.quit(); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) start(game);
        else game.quit();
    }
}
// Advance the title screen's animation clock.
void MenuState::update(float dt, Controls, StateStack&) { age_ += dt; }
// Paint the title artwork and menu choices.
void MenuState::render(SceneCanvas& c) const {
    c.screen();
    Background{}.render(c, District::Street, 114 + std::sin(age_ * .30f) * 103, age_);
    drawPlatform(c, {0, 614, viewWidth, 120}, District::Street, false);
    drawDessert(c, "king", {846, 244, 330, 350}, age_, -1, false);
    drawDessert(c, "jar", {765, 500, 98, 113}, age_ + 1, -1, false);
    drawDessert(c, "ashtota", {1080, 520, 133, 100}, age_ + 2, -1, false);
    c.box({82, 73, 684, 498}, {30, 25, 52, 242});
    c.box({82, 73, 684, 7}, gold);
    // Draw the fallback title artwork if the logo is missing.
    if (!c.sprite("ui/logo", {114, 88, 319, 184}, 0, false, false)) {
        c.text({120, 113}, "ESCAPE FROM", 56, ivory);
        c.text({115, 181}, "PISTACHIO", 76, neon);
    }
    c.text({121, 272}, "DESSERTS HAVE TAKEN OVER CAIRO", 18, gold);
    options_.render(c);
    c.text({121, 495}, "A / D  MOVE     W  JUMP     SHIFT  SPRINT", 16, ivory);
    c.text({121, 526}, "L / LMB  ATTACK     1-4  WEAPON     ESC  PAUSE", 16, ivory);
}
// Create the requested stage with its incoming score and player state.
PlayState::PlayState(const std::filesystem::path& path, int stage, int score,
                     std::unique_ptr<Player> traveler, int incomingPistachios)
    : entryScore_(score), entryPistachios_(traveler ? traveler->pistachios() : incomingPistachios),
      level_(path, stage, score, std::move(traveler), entryPistachios_) {}
// Handle pause requests during play.
void PlayState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel || input.action == Action::FocusLost)
        game.overlay(std::make_unique<PauseState>(level_.stage(), entryScore_, entryPistachios_));
}
// Advance the level and select the next screen after defeat or completion.
void PlayState::update(float dt, Controls controls, StateStack& game) {
    const auto status = level_.update(controls, dt);
    for (const auto cue : level_.takeCues()) game.play(cue);
    if (status == LevelStatus::Playing) return;
    // Overlay the retry screen while preserving the defeated stage below it.
    if (status == LevelStatus::Defeated) {
        game.overlay(std::make_unique<GameOverState>(level_.stage(), entryScore_, level_.score(), entryPistachios_));
        return;
    }

    game.play(Cue::Clear);
    // Show victory on the final stage or carry the player into the next stage.
    if (level_.stage() == Level::stageCount) {
        game.replace(std::make_unique<VictoryState>(level_.score(), level_.player().pistachios()));
    } else {
        game.replace(std::make_unique<PlayState>(game.levels(), level_.stage() + 1, level_.score(),
                                                 level_.takePlayer()));
    }
}
// Draw the backdrop, scrolling world and screen-space HUD.
void PlayState::render(SceneCanvas& c) const {
    c.shake(level_.screenShake());
    c.screen();
    level_.renderBackground(c);
    c.world(level_.cameraLeft());
    level_.renderWorld(c);
    c.screen();
    level_.renderHUD(c);
    c.shake({});
}
// Apply the selected pause-menu action.
void PauseState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel) { game.dismiss(); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) game.dismiss();
        else if (*selection == 1) start(game, stage_, entryScore_, entryPistachios_);
        else menu(game);
    }
}
// Draw the pause overlay above the frozen playfield.
void PauseState::render(SceneCanvas& c) const {
    panel(c, "PAUSED", "Press Esc to resume", neon);
    options_.render(c);
}
// Handle the selection made after a defeat.
void GameOverState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Restart) { start(game, stage_, entryScore_, entryPistachios_); return; }
    if (input.action == Action::Cancel) { menu(game); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) start(game, stage_, entryScore_, entryPistachios_);
        else menu(game);
    }
}
// Display the result and the available game-over choices.
void GameOverState::render(SceneCanvas& c) const {
    panel(c, "GAME OVER", "SCORE " + std::to_string(score_) + "   /   R TO RETRY", {255, 126, 119});
    options_.render(c);
}
// Handle the selection on the victory screen.
void VictoryState::handle(const StateInput& input, StateStack& game) {
    if (input.action == Action::Cancel) { menu(game); return; }
    if (const auto selection = options_.handle(input)) {
        if (*selection == 0) start(game);
        else if (*selection == 1) menu(game);
        else game.quit();
    }
}
// Draw the campaign result and final rewards.
void VictoryState::render(SceneCanvas& c) const {
    c.screen();
    Background{}.render(c, District::Street, 340, age_);
    panel(c, "YOU ESCAPED!", "FINAL SCORE " + std::to_string(score_) + "   NUTS " + std::to_string(nuts_), neon);
    options_.render(c);
    for (int i = 0; i < 32; ++i) {
        const float y = std::fmod(i * 97.f + age_ * (28 + i % 5), viewHeight);
        const float x = (i % 2 ? 990.f : 22.f) + (i * 49) % 255;
        c.box({x + std::sin(y * .03f) * 8, y, 7, 9}, i % 3 ? neon : gold);
    }
}
}

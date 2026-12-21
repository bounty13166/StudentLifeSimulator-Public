#pragma once
#include "world/Types.hpp"
#include <filesystem>
#include <memory>
#include <vector>

namespace pistachio {
class StateStack;
class SceneCanvas;
// Identify input actions understood by the screen stack.
enum class Action { Confirm, Cancel, Restart, Up, Down, Click, FocusLost };
// Carry an input action and its pointer position.
struct StateInput { Action action; Vec cursor{}; };

// Define how each screen handles input, advances time and draws itself.
class GameState {
public:
    virtual ~GameState() = default;
    virtual void handle(const StateInput& input, StateStack& state) = 0;
    virtual void update(float dt, Controls controls, StateStack& state) = 0;
    virtual void render(SceneCanvas& surface) const = 0;
};

// Keep the active screens and apply transitions after their callbacks return.
class StateStack {
public:
    explicit StateStack(std::filesystem::path levels);
    bool handle(const StateInput& input);
    bool update(float dt, Controls controls);
    void render(SceneCanvas& canvas) const;
    void replace(std::unique_ptr<GameState> state);
    void overlay(std::unique_ptr<GameState> state);
    void dismiss();
    void quit();
    // Let the widget know when a quit request has taken effect.
    bool closed() const { return closed_; }
    // Share the level directory with newly created play screens.
    const std::filesystem::path& levels() const { return levels_; }
    // Queue a sound for the widget to play after the update.
    void play(Cue cue) { sounds_.push_back(cue); }
    std::vector<Cue> takeSounds();
private:
    // Record the transition requested by the current screen.
    enum class Change { None, Replace, Overlay, Dismiss, Quit };
    bool applyChange();
    std::filesystem::path levels_;
    std::vector<std::unique_ptr<GameState>> states_;
    std::unique_ptr<GameState> next_;
    std::vector<Cue> sounds_;
    Change change_{Change::None};
    bool closed_{};
};
}

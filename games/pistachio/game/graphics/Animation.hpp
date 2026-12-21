#pragma once
#include "world/Types.hpp"
#include <vector>

namespace pistachio {
// Store a sprite frame's crop rectangle and alignment pivot.
struct AnimationFrame { int x, y, w, h; Vec pivot; };
// Select a sprite frame from elapsed time and clip playback settings.
class Animation {
public:
    Animation(std::vector<AnimationFrame> frames, float fps, bool looping);
    const AnimationFrame& frame(float seconds) const;
private:
    std::vector<AnimationFrame> frames_;
    float fps_;
    bool looping_;
};

// Identify the visual action an actor is performing.
enum class Pose { Idle, Run, Jump, Attack, Knife, Gun, Punch, Throw, Hurt, Death };
// Track the active pose and how long it has been playing.
class Animator {
public:
    void advance(Pose pose, float dt, bool restart = false);
    std::string_view clip() const;
    // Supply elapsed pose time for frame selection.
    float time() const { return time_; }
private:
    Pose pose_{Pose::Idle};
    float time_{};
};
}

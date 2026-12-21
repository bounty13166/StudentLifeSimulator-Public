#include "graphics/Animation.hpp"
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace pistachio {
// Initialize the clip's frame sequence, playback rate and looping mode.
Animation::Animation(std::vector<AnimationFrame> frames, float fps, bool looping)
    : frames_(std::move(frames)), fps_(fps), looping_(looping) {
    if (frames_.empty() || !std::isfinite(fps_) || fps_ <= 0)
        throw std::invalid_argument("Animation requires frames and a positive frame rate");
}
// Convert elapsed seconds to a frame, looping or holding the final frame.
const AnimationFrame& Animation::frame(float seconds) const {
    const float tick = std::floor(std::max(0.f, seconds) * fps_);
    const auto index = looping_ ? std::fmod(tick, static_cast<float>(frames_.size()))
                               : std::min(tick, static_cast<float>(frames_.size() - 1));
    return frames_[static_cast<std::size_t>(index)];
}
// Restart the clock on a pose change or explicit restart.
void Animator::advance(Pose pose, float dt, bool restart) {
    time_ = pose != pose_ || restart ? 0.f : time_ + dt;
    pose_ = pose;
}
// Map the current pose to the clip name used by the atlas.
std::string_view Animator::clip() const {
    static constexpr std::array<std::string_view, 10> names{
        "idle", "run", "jump", "attack", "knife_attack", "gun_attack", "punch", "throw", "hurt", "death"
    };
    return names.at(static_cast<std::size_t>(pose_));
}
}

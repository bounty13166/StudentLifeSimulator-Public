#pragma once
#include "World.hpp"
#include <QObject>
#include <QTimer>
#include <chrono>

// Translate Qt input and elapsed real time into changes to the simulated world.
class WorldController final : public QObject {
    Q_OBJECT
public:
    // Poll elapsed time between Qt timer callbacks.
    explicit WorldController(QObject* parent) : QObject(parent) {
        timer_.setInterval(40);
        connect(&timer_, &QTimer::timeout, this, &WorldController::syncClock);
    }
    WorldSnapshot snapshot() const { return world_.snapshot(); }
    // Let the UI check activity eligibility against current world rules.
    bool canSelectActivity(Activity activity) const { return world_.canSelectActivity(activity); }
    // Let the UI check travel eligibility before offering a doorway.
    bool canEnter(Location destination) const { return world_.canEnter(destination); }
    // Bring the clock up to date before changing what the student is doing.
    bool selectActivity(Activity activity) {
        syncClock();
        if (!world_.selectActivity(activity))
            return false;
        emit changed(snapshot());
        return true;
    }
    // Apply elapsed time in the old room before requesting travel.
    bool enter(Location destination) {
        syncClock();
        if (!world_.enter(destination))
            return false;
        emit changed(snapshot());
        return true;
    }
    // Grade the paper and restart elapsed-time accounting at hand-in.
    bool submitExam(const Exam::Answers& answers) {
        if (!world_.submitExam(answers)) return false;
        last_ = Clock::now();
        remainder_ = {};
        const auto state = snapshot();
        // Stop automatic updates if submission ended the run.
        if (state.gameOver() && timer_.isActive()) {
            timer_.stop();
            emit playingChanged(false);
        }
        emit eventOccurred({state.ticks, state.exam.result == ExamResult::Passed ? "OOP exam passed" : "OOP exam failed"});
        emit changed(state);
        return true;
    }
    // Stop playback before replacing the simulation with a fresh world.
    void restart() {
        timer_.stop();
        remainder_ = {};
        world_ = World{};
        emit playingChanged(false);
        emit changed(snapshot());
    }
    // Settle elapsed time at the old rate before switching speed.
    void setPlaybackRate(int rate) {
        if (rate != 1 && rate != 5 && rate != 20)
            return;
        syncClock();
        rate_ = rate;
    }
    // Allow single stepping while playback is paused.
    void nextTick() {
        if (!timer_.isActive() && !world_.gameOver())
            advance(1);
    }
    // Measure elapsed time from the instant playback starts.
    void play() {
        if (timer_.isActive() || world_.gameOver())
            return;
        last_ = Clock::now();
        timer_.start();
        emit playingChanged(true);
    }
    // Settle outstanding ticks before stopping the timer.
    void pause() {
        if (!timer_.isActive())
            return;
        syncClock();
        if (!timer_.isActive())
            return; // A terminal tick already stopped playback.
        timer_.stop();
        emit playingChanged(false);
    }
signals:
    void changed(const WorldSnapshot& snapshot);
    void eventOccurred(const WorldEvent& event);
    void playingChanged(bool playing);

private:
    using Clock = std::chrono::steady_clock;
    // Carry fractional ticks forward so callback timing does not lose simulated time.
    void syncClock() {
        if (!timer_.isActive())
            return;
        const auto now = Clock::now();
        remainder_ += (now - last_) * rate_;
        last_ = now;
        constexpr auto tickLength = std::chrono::milliseconds(1500);
        const auto ticks = remainder_ / tickLength;
        remainder_ -= ticks * tickLength;
        if (ticks > 0)
            advance(ticks);
    }
    // Publish each event and send observers the final snapshot.
    void advance(std::int64_t ticks) {
        // Consume accumulated simulation ticks and publish their events.
        for (std::int64_t i = 0; i < ticks && !world_.gameOver(); ++i)
            for (const auto& event : world_.tick())
                emit eventOccurred(event);
        const auto state = snapshot();
        if (state.gameOver() && timer_.isActive()) {
            timer_.stop();
            emit playingChanged(false);
        }
        emit changed(state);
    }
    World world_;
    QTimer timer_;
    Clock::time_point last_;
    Clock::duration remainder_{};
    int rate_ = 1;
};

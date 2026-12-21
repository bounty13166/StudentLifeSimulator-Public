#pragma once
#include <string>
#include <utility>
#include <algorithm>
#include <memory>
#include <vector>
#include <array>
#include <cstdint>

// Activity

// Identify the three places the student can visit.
enum class Location { Apartment, University, Courtyard };

// Identify the action applied to the student's needs each tick.
enum class Activity {
    Idle,
    Study,
    Sleep,
    Chat,
    Eat,
    Relax,
    SitExam,
    WriteExam,
    Football,
    PetDog,
    Gaming
};

// Entity

// Give the student and each need a stable identifier and a display name.
class Entity {
public:
    virtual ~Entity() = 0;
    // Expose the stable identifier used by game code.
    const std::string& id() const noexcept { return id_; }
    // Expose the name used for display.
    const std::string& name() const noexcept { return name_; }

protected:
    // Take ownership of the identifier and display name.
    Entity(std::string id, std::string name) : id_(std::move(id)), name_(std::move(name)) {}

private:
    std::string id_, name_;
};
inline Entity::~Entity() = default;

// Need

// Abstraction: every need implements the same update for a simulation tick.
class Need : public Entity {
public:
    virtual void tick(Activity activity = Activity::Idle) = 0;
    // Read the current bounded value for the student's status display.
    double value() const noexcept { return value_; }

protected:
    // Clamp the starting reading and store the base change per tick.
    Need(std::string id, std::string name, double value, double rate)
        : Entity(std::move(id), std::move(name)), value_(std::clamp(value, 0.0, 100.0)), rate_(rate) {}
    // Encapsulation: subclasses supply a bonus. Need keeps its private value within [0, 100].
    void applyRate(double bonus = 0) noexcept { value_ = std::clamp(value_ + rate_ + bonus, 0.0, 100.0); }

private:
    double value_, rate_;
};

// Inheritance: the four concrete needs share identity, value storage and clamping through Need.
class Energy final : public Need {
public:
    // Start energy at 80 with a base loss of 0.25 per tick.
    Energy() : Need("energy", "Energy", 80, -0.25) {}
    void tick(Activity activity = Activity::Idle) override;
};

// Track how eating changes the student's hunger reading.
class Hunger final : public Need {
public:
    // Start hunger at 70 with a base loss of 0.3 per tick.
    Hunger() : Need("hunger", "Hunger", 70, -0.3) {}
    void tick(Activity activity = Activity::Idle) override;
};

// Track the social effect of conversations and courtyard activities.
class Social final : public Need {
public:
    // Start social at 60 with a base loss of 0.1 per tick.
    Social() : Need("social", "Social", 60, -0.1) {}
    void tick(Activity activity = Activity::Idle) override;
};

// Track stress changes during work, rest and leisure.
class Stress final : public Need {
public:
    // Start stress at 20 with a base increase of 0.15 per tick.
    Stress() : Need("stress", "Stress", 20, 0.15) {}
    void tick(Activity activity = Activity::Idle) override;
};

// Character

// Package a need's identity and current value for display.
struct NeedReading {
    std::string id, name;
    double value;
};

// Own the student's needs and advance them together.
class Character final : public Entity {
public:
    Character();
    void tick(Activity activity = Activity::Idle);
    std::vector<NeedReading> readings() const;

private:
    std::vector<std::unique_ptr<Need>> needs_;
};

// Exam

// Keep each question's prompt, choices and correct index together.
struct ExamQuestion {
    const char* prompt;
    std::array<const char*, 3> choices;
    int correct;
};

// Track whether the daily exam is pending, passed, failed or missed.
enum class ExamResult { Upcoming, Passed, Failed, Missed };

// Store the exam schedule, answer key and current sitting's result.
struct Exam {
    static constexpr int opens = 15;
    static constexpr int deadline = 48;
    static constexpr int duration = 4;
    static constexpr int target = 3;
    static constexpr std::array<ExamQuestion, 5> questions{{
        {"What is an object?", {"A loop", "An instance of a class", "A source file"}, 1},
        {"Which keyword restricts access to a class's members in C++?", {"private", "public", "virtual"}, 0},
        {"What does inheritance let a derived class do?", {"Delete its base class", "Skip all constructors", "Reuse its base class's behavior"}, 2},
        {"Which C++ function runs when an object is created?", {"Its destructor", "Its constructor", "Its getter"}, 1},
        {"A virtual draw() paints each shape differently. Which idea is this?", {"Polymorphism", "Compilation", "Recursion"}, 0}
    }};
    using Answers = std::array<int, questions.size()>;
    int minutesWritten = 0; // Counts completed 15-minute writing ticks.
    ExamResult result = ExamResult::Upcoming;
    int score = 0;
    // End the run on a failed paper or a missed sitting.
    bool endsRun() const { return result == ExamResult::Failed || result == ExamResult::Missed; }
};

// World

// Convert ticks to simulated time and identify the overnight interval.
struct DayCycle {
    static constexpr int minutesPerTick = 15;
    static constexpr int ticksPerDay = 1440 / minutesPerTick;
    static constexpr int dawn = 6 * 60;
    static constexpr int bedtime = 21 * 60;
    // Treat the interval from 21:00 until 06:00 as night.
    static bool isNight(int minute) { return minute >= bedtime || minute < dawn; }
};

// Copy the world state needed to render a single update.
struct WorldSnapshot {
    std::uint64_t ticks;
    std::vector<NeedReading> needs;
    std::string studentName;
    Activity activity;
    int minuteOfDay;
    bool powerOn;
    Location location;
    std::uint64_t day;
    Exam exam;
    int dayTick, studyMinutes, lastNightSleep;
    bool exhausted;
    // Let screens detect exhaustion or a terminal exam result from the snapshot.
    bool gameOver() const { return exhausted || exam.endsRun(); }
};

// Tag a player-facing event with the tick when it occurred.
struct WorldEvent {
    std::uint64_t minute; // Tick at which the event occurred.
    std::string message;
};

// Own the clock, character and exam and enforce the rules for changing them.
class World {
public:
    // Stop play when the student is exhausted or the exam ends the run.
    bool gameOver() const { return exhausted_ || exam_.endsRun(); }
    bool canEnter(Location destination) const;
    bool canSelectActivity(Activity activity) const;
    bool enter(Location location);
    bool selectActivity(Activity activity);
    bool submitExam(const Exam::Answers& answers);
    void setSpeed(int multiplier);
    std::vector<WorldEvent> tick();
    WorldSnapshot snapshot() const;

private:
    int minuteOfDay() const;
    bool powerOn() const;
    void sleepUntilMorning();
    void startExamIfReady();
    void updateExamResult(std::vector<WorldEvent>& events);
    // Wrap the total tick count to the current day.
    int dayTick() const { return static_cast<int>(ticks_ % DayCycle::ticksPerDay); }
    int studyMinutes_ = 0, lastNightSleep_ = 0;
    bool exhausted_ = false;
    Location location_ = Location::Apartment;
    Activity activity_ = Activity::Idle;
    Character character_;
    Exam exam_;
    std::uint64_t ticks_ = 0;
    int speed_ = 1;
};

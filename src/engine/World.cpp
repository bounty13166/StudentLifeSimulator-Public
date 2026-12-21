#include "World.hpp"
#include <stdexcept>

// Need

// Apply the activity's energy cost or recovery on top of its base rate.
void Energy::tick(Activity activity) {
    double bonus = 0;
    switch (activity) {
    case Activity::Relax:
        bonus = 1.0;
        break;
    case Activity::Football:
        bonus = -1.0;
        break;
    case Activity::Gaming:
        bonus = -0.8;
        break;
    case Activity::WriteExam:
        bonus = -1.75;
        break;
    case Activity::Sleep:
        bonus = 2.5;
        break;
    case Activity::Study:
        bonus = -0.5;
        break;
    default:
        break;
    }
    applyRate(bonus);
}

// Eating offsets the usual per-tick change.
void Hunger::tick(Activity activity) {
    applyRate(activity == Activity::Eat ? 2.0 : 0);
}

// Team play, outdoor downtime and chatting have different social effects.
void Social::tick(Activity activity) {
    // Apply the larger social bonus for football.
    if (activity == Activity::Football) {
        applyRate(2.1);
        return;
    }
    // Apply the same social bonus to petting the dog and relaxing.
    if (activity == Activity::PetDog || activity == Activity::Relax) {
        applyRate(1.0);
        return;
    }
    applyRate(activity == Activity::Chat ? 2.0 : 0);
}

// Exam writing and relaxing activities have separate stress adjustments.
void Stress::tick(Activity activity) {
    // Use the writing-specific stress adjustment for an exam tick.
    if (activity == Activity::WriteExam) {
        applyRate(-0.65);
        return;
    }
    const bool reducesStress = activity == Activity::Chat || activity == Activity::PetDog ||
                               activity == Activity::Football || activity == Activity::Relax ||
                               activity == Activity::Sleep;
    applyRate(reducesStress ? -0.8 : 0);
}

// Character

// Create one energy, hunger, social and stress need for the student.
Character::Character() : Entity("student", "Cairo student") {
    needs_.push_back(std::make_unique<Energy>());
    needs_.push_back(std::make_unique<Hunger>());
    needs_.push_back(std::make_unique<Social>());
    needs_.push_back(std::make_unique<Stress>());
}

// Dispatch the current activity to each need's own tick implementation.
void Character::tick(Activity activity) {
    // Polymorphism: the same call runs Energy::tick, Hunger::tick, or another override
    // according to the concrete object owned by each pointer.
    for (auto& need : needs_)
        need->tick(activity);
}

// Copy the current readings for callers to display.
std::vector<NeedReading> Character::readings() const {
    std::vector<NeedReading> result;
    result.reserve(needs_.size());
    for (const auto& need : needs_)
        result.push_back({need->id(), need->name(), need->value()});
    return result;
}

// World

// Convert elapsed ticks to a clock time that wraps at midnight.
int World::minuteOfDay() const {
    return static_cast<int>((DayCycle::dawn + dayTick() * DayCycle::minutesPerTick) % 1440);
}

// The nightly outage applies only inside the apartment.
bool World::powerOn() const {
    if (location_ != Location::Apartment)
        return true;
    return !DayCycle::isNight(minuteOfDay());
}

// Travel between campus and the courtyard passes through the apartment.
bool World::canEnter(Location destination) const {
    if (activity_ == Activity::WriteExam || gameOver() || (destination == Location::University && DayCycle::isNight(minuteOfDay())))
        return false;
    return destination == location_ || location_ == Location::Apartment ||
           destination == Location::Apartment;
}

// Changing rooms ends the current activity and clears unfinished exam time.
bool World::enter(Location destination) {
    if (!canEnter(destination))
        return false;
    if (destination == location_)
        return true;
    activity_ = Activity::Idle;
    if (exam_.result == ExamResult::Upcoming)
        exam_.minutesWritten = 0;
    location_ = destination;
    return true;
}

// Check the room, power and exam schedule before allowing a player's choice.
bool World::canSelectActivity(Activity activity) const {
    if (gameOver() || activity_ == Activity::WriteExam)
        return false;
    // Match each action to its room, power or exam requirements.
    switch (activity) {
    case Activity::Study:
        return location_ != Location::Courtyard && powerOn();
    case Activity::Football:
    case Activity::PetDog:
    case Activity::Relax:
        return location_ == Location::Courtyard;
    case Activity::WriteExam:
        return false; // Only the clock starts a sitting.
    case Activity::SitExam:
        return dayTick() < Exam::deadline && location_ == Location::University &&
               exam_.result == ExamResult::Upcoming;
    case Activity::Eat:
    case Activity::Sleep:
    case Activity::Chat:
    case Activity::Gaming:
        return location_ == Location::Apartment;
    case Activity::Idle:
        return true;
    }
    return true;
}

// Some choices take effect immediately when the clock is already in their time window.
bool World::selectActivity(Activity activity) {
    if (!canSelectActivity(activity))
        return false;
    activity_ = activity;
    startExamIfReady();
    if (activity == Activity::Sleep && DayCycle::isNight(minuteOfDay()))
        sleepUntilMorning();
    return true;
}

// Apply sleep for every remaining tick before resetting the next day's study and exam state.
void World::sleepUntilMorning() {
    const int remaining = DayCycle::ticksPerDay - dayTick();
    for (int step = 0; step < remaining; ++step)
        character_.tick(Activity::Sleep);
    ticks_ += remaining;
    lastNightSleep_ = remaining * DayCycle::minutesPerTick;
    studyMinutes_ = 0;
    activity_ = Activity::Idle;
    exam_ = Exam{};
}

// Zero pauses the simulation. Positive values determine the steps per tick call.
void World::setSpeed(int multiplier) {
    if (multiplier < 0)
        throw std::invalid_argument("Speed must be nonnegative");
    speed_ = multiplier;
}

// A seated student receives the paper when the exam opens.
void World::startExamIfReady() {
    if (activity_ != Activity::SitExam || dayTick() < Exam::opens)
        return;
    activity_ = Activity::WriteExam;
}

// Validate the entire paper before changing the student's needs, clock or score.
bool World::submitExam(const Exam::Answers& answers) {
    if (activity_ != Activity::WriteExam || exam_.result != ExamResult::Upcoming)
        return false;
    int correct = 0;
    // Reject invalid choices and count matches against the answer key.
    for (std::size_t i = 0; i < answers.size(); ++i) {
        const auto& question = Exam::questions[i];
        if (answers[i] < 0 || answers[i] >= static_cast<int>(question.choices.size()))
            return false;
        if (answers[i] == question.correct) ++correct;
    }
    // The player has unlimited reading time. Handing in spends one simulated hour.
    for (int i = 0; i < Exam::duration; ++i) character_.tick(Activity::WriteExam);
    ticks_ += Exam::duration;
    exam_.minutesWritten = Exam::duration;
    exam_.score = correct;
    exam_.result = correct >= Exam::target ? ExamResult::Passed : ExamResult::Failed;
    activity_ = Activity::Idle;
    if (exam_.endsRun()) location_ = Location::Apartment;
    return true;
}

// Announce the opening and mark an unattended sitting missed at its deadline.
void World::updateExamResult(std::vector<WorldEvent>& events) {
    if (dayTick() == Exam::opens)
        events.push_back({ticks_, "The teacher is handing out exam papers"});
    startExamIfReady();
    // Mark the sitting missed when the deadline passes without a writer.
    if (dayTick() >= Exam::deadline && exam_.result == ExamResult::Upcoming &&
               activity_ != Activity::WriteExam) {
        exam_.result = ExamResult::Missed;
        events.push_back({ticks_, "Missed the OOP exam"});
    }
}

// Advance one step at a time so faster playback still processes each scheduled event.
std::vector<WorldEvent> World::tick() {
    std::vector<WorldEvent> events;
    // Stop stepping as soon as the run ends or the exam paper opens.
    for (int step = 0; step < speed_ && !gameOver() && activity_ != Activity::WriteExam; ++step) {
        if (activity_ == Activity::Study)
            studyMinutes_ += DayCycle::minutesPerTick;
        const bool hadPower = powerOn();
        character_.tick(activity_);
        ++ticks_;
        // Crossing a power boundary can interrupt a study session.
        if (hadPower != powerOn()) {
            if (!powerOn() && activity_ == Activity::Study)
                activity_ = Activity::Idle;
            events.push_back({ticks_, powerOn() ? "Morning lights on" : "Lights off for the night"});
        }
        updateExamResult(events);
        // Return to the apartment and stop the step loop after a terminal exam result.
        if (exam_.endsRun()) {
            location_ = Location::Apartment;
            activity_ = Activity::Idle;
            break;
        }
        if (ticks_ == 1)
            events.push_back({ticks_, "Simulation started"});
        // At bedtime campus closes and a student already in bed sleeps through to dawn.
        if (minuteOfDay() == DayCycle::bedtime) {
            // Move the student home when campus closes.
            if (location_ == Location::University) {
                location_ = Location::Apartment;
                activity_ = Activity::Idle;
                events.push_back({ticks_, "Campus closed. Back at the apartment."});
            }
            // Fast-forward to dawn if the student is already sleeping at bedtime.
            if (activity_ == Activity::Sleep) {
                sleepUntilMorning();
                events.push_back({ticks_, "Woke up at 06:00"});
                break;
            }
            events.push_back({ticks_, "Nightfall: use the bed to sleep until 06:00"});
        }
        if (dayTick() == 0) {
            // A sleeping student already advanced to dawn in sleepUntilMorning().
            exhausted_ = true;
            location_ = Location::Apartment;
            activity_ = Activity::Idle;
            events.push_back({ticks_, "Dawn after an all-nighter"});
        }
    }
    return events;
}

// Capture a consistent view for callers after all changes for this step are complete.
WorldSnapshot World::snapshot() const {
    return {ticks_,
            character_.readings(),
            character_.name(),
            activity_,
            minuteOfDay(),
            powerOn(),
            location_,
            1 + ticks_ / DayCycle::ticksPerDay,
            exam_,
            dayTick(),
            studyMinutes_,
            lastNightSleep_,
            exhausted_};
}

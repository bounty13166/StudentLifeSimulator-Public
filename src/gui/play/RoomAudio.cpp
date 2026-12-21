#include "RoomAudio.hpp"
#include "ApartmentCanvas.hpp"
#include <QSoundEffect>

// Load room sounds and connect playback to movement and world events.
RoomAudio::RoomAudio(WorldController* controller, ApartmentCanvas* canvas)
    : QObject(canvas), state_(controller->snapshot()) {
    Q_INIT_RESOURCE(student_audio);
    // Configure volume and repetition separately for each bundled cue.
    for (const auto* name : {"step", "step_right", "eat", "phone", "sleep", "study", "hall", "yard", "ball", "dog"}) {
        auto* effect = new QSoundEffect(this);
        const QString id = QString::fromLatin1(name);
        effect->setSource(QUrl("qrc:/audio/" + id + ".wav"));
        effect->setVolume(id == "yard" || id == "hall" ? 0.22f : 0.36f);
        effect->setLoopCount((id == "phone" || id == "hall" || id == "yard") ? QSoundEffect::Infinite : 1);
        cues_.emplace(id, effect);
    }
    // Refresh playback whenever the simulation starts or pauses.
    connect(controller, &WorldController::playingChanged, this, [this](bool on) {
        playing_ = on;
        refresh();
    });
    // Detect a completed night's sleep from successive world snapshots.
    connect(controller, &WorldController::changed, this, [this](const WorldSnapshot& state) {
        const bool slept = state.day > state_.day && !state.exhausted;
        state_ = state;
        refresh();
        // Play the sleep cue after waking if room sounds are enabled.
        if (slept && playing_ && !muted_) {
            auto* sleep = cues_.at("sleep");
            sleep->setLoopCount(1);
            sleep->play();
        }
    });
    // Alternate left and right footstep sounds as the avatar walks.
    connect(canvas, &ApartmentCanvas::footstep, this, [this] {
        if (!playing_ || muted_ || state_.gameOver()) return;
        cues_.at(rightFoot_ ? "step_right" : "step")->play();
        rightFoot_ = !rightFoot_;
    });
}
// Apply the mute setting to active sounds immediately.
void RoomAudio::setMuted(bool muted) {
    muted_ = muted;
    refresh();
}
// Switch the selected sound only when its ID changes.
void RoomAudio::selectLoop(QString& previous, const QString& next) {
    if (previous == next) return;
    if (!previous.isEmpty()) cues_.at(previous)->stop();
    previous = next;
    // Start the replacement cue after stopping its predecessor.
    if (!next.isEmpty()) {
        auto* effect = cues_.at(next);
        effect->play();
    }
}
// Select the activity cue and room ambience for the current snapshot.
void RoomAudio::refresh() {
    // Stop active sounds when paused, muted or at the end of the run.
    if (!playing_ || muted_ || state_.gameOver()) {
        for (const auto& entry : cues_) if (entry.second->isPlaying()) entry.second->stop();
        activity_.clear();
        ambience_.clear();
        return;
    }
    QString action;
    switch (state_.activity) {
    case Activity::Eat: action = "eat"; break;
    case Activity::Chat: action = "phone"; break;
    case Activity::Sleep: action = "sleep"; break;
    case Activity::Study: action = "study"; break;
    case Activity::Football: action = "ball"; break;
    case Activity::PetDog: action = "dog"; break;
    default: break;
    }
    selectLoop(activity_, action);
    selectLoop(ambience_, state_.location == Location::University ? "hall" :
                          state_.location == Location::Courtyard ? "yard" : "");
}

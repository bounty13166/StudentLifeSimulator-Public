#include "ApartmentCanvas.hpp"
#include "Avatar.hpp"
#include <QFontMetricsF>
#include <algorithm>

namespace {
// Draw a doorway at the transition between rooms.
void paintDoor(QPainter& p, const Door& door) {
    const auto sill = door.sill();
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#c9b596"));
    p.drawRect(sill);
    const QPointF axis = door.outwardDirection(), across(-axis.y(), axis.x()), mid = sill.center();
    const double half = (axis.x() != 0 ? sill.height() : sill.width()) / 2;
    const double depth = (axis.x() != 0 ? sill.width() : sill.height()) / 2;
    // Draw the jambs on opposite sides of the doorway.
    for (int side : {-1, 1}) {
        const QPointF jamb = mid + across * (side * (half - 1));
        p.setPen(QPen(QColor("#796754"), 2.5));
        p.drawLine(jamb - axis * depth, jamb + axis * depth);
    }
    p.setPen(QPen(QColor("#716655"), 1.8, Qt::SolidLine, Qt::RoundCap));
    p.drawPolyline(QPolygonF{mid - axis * 3 + across * 4, mid + axis * 3, mid - axis * 3 - across * 4});
    p.restore();
}
// Set the font used for labels painted over the room.
QFont labelFont(int size) {
    QFont f("Work Sans");
    f.setPixelSize(size);
    f.setWeight(QFont::DemiBold);
    return f;
}
}

// Connect the room canvas to world updates and its animation timer.
ApartmentCanvas::ApartmentCanvas(WorldController* controller, Appearance look)
    : controller_(controller), look_(look), state_(controller->snapshot()) {
    setMinimumSize(340, 215);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName("Walkable room");
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // Reconcile the avatar's route and pose with the incoming world state.
    connect(controller, &WorldController::changed, this, [this](const WorldSnapshot& next) {
        const bool startEnding = next.gameOver() && !state_.gameOver();
        // Capture the avatar's starting point for the ending.
        if (startEnding) {
            launchFrom_ = state_.location == Location::Apartment ? avatarFeet() : QPointF(240, 211);
            elapsed_.restart();
        }
        // Discard travel and furniture state when the scene changes or the run resets.
        if (next.location != state_.location || next.ticks < state_.ticks || startEnding) {
            clearRoute();
            keys_.clear();
            speed_ = 0;
            if (next.ticks < state_.ticks)
                feet_ = {240, 211};
            else if (next.location != state_.location) {
                // Find the entrance in the new room that leads back to the previous one.
                for (const auto& entrance : sceneFor(next.location).exits())
                    if (entrance.destination == state_.location) {
                        feet_ = entrance.threshold.center();
                        break;
                    }
            }
            occupied_.reset();
            endingTime_ = gait_ = poseProgress_ = wakeTime_ = 0;
            deniedUntil_ = 0;
        }
        // Briefly retain the sleeping pose as the student wakes.
        if (occupied_ && occupied_->activity == Activity::Sleep && next.day > state_.day &&
            !next.exhausted)
            wakeTime_ = 1.45;
        state_ = next;
        refreshBubble();
        update();
    });
    // Synchronize animation input with the controller's play state.
    connect(controller, &WorldController::playingChanged, this, [this](bool on) {
        playing_ = on;
        elapsed_.restart();
        if (!on)
            keys_.clear();
        refreshBubble();
        update();
    });
    elapsed_.start();
    frames_.setTimerType(Qt::PreciseTimer);
    connect(&frames_, &QTimer::timeout, this, &ApartmentCanvas::frame);
    frames_.start(16);
    refreshBubble();
}
// Fit the logical room into the widget with a centered, uniform scale.
QTransform ApartmentCanvas::sceneTransform() const {
    const double scale = std::min(width() / sceneBounds.width(), height() / sceneBounds.height());
    QTransform t;
    t.translate(width() / 2., height() / 2.);
    t.scale(scale, scale);
    t.translate(-sceneBounds.center().x(), -sceneBounds.center().y());
    return t;
}
// Return the movement controls or the reason the run ended.
QString ApartmentCanvas::description() const {
    if (state_.gameOver())
        return WindowEnding::reason(state_);
    return tr("WASD to walk   /   E to interact");
}
// Choose the prompt corresponding to the student's activity.
QString ApartmentCanvas::activityText() const {
    if (state_.gameOver())
        return tr("Game over. %1. %2").arg(WindowEnding::scoreText(state_), WindowEnding::reason(state_));
    if (wakeTime_ > 0)
        return wakeTime_ > 0.45 ? "Sleeping" : "Waking up";
    if (seconds_ < deniedUntil_)
        return denied_;
    if (!destination_.isEmpty())
        return destination_;
    if (auto hit = nearbyInteraction(); hit && hit->inReach)
        return QStringLiteral("E · ") + hit->verb;
    if (speed_ > 1)
        return "Walking";
    switch (state_.activity) {
    case Activity::Study:
        return "Studying";
    case Activity::Eat:
        return "Eating";
    case Activity::Sleep:
        return "Sleeping";
    case Activity::Chat:
        return "Calling a friend";
    case Activity::Gaming:
        return "Playing console";
    case Activity::SitExam:
        return "Waiting for the exam";
    case Activity::WriteExam:
        return "Answering the OOP exam";
    case Activity::Relax:
        return "Resting on the bench";
    case Activity::Football:
        return "Playing football";
    case Activity::PetDog:
        return "Petting the dog";
    default:
        return "Taking a break";
    }
}
// Notify the screen when the interaction bubble changes.
void ApartmentCanvas::refreshBubble() {
    auto text = activityText();
    // Emit a new prompt only when its displayed text changes.
    if (text != bubble_) {
        changedAt_ = seconds_;
        bubble_ = text;
        setAccessibleDescription(text);
        emit promptChanged(description());
    }
}

// Measure and position the bubble around its current text.
QRectF ApartmentCanvas::bubbleRect() const {
    const double w = QFontMetricsF(labelFont(9)).horizontalAdvance(bubble_) + 16;
    const double slide = 2 * std::clamp(1 - (seconds_ - changedAt_) / 0.16, 0., 1.);
    auto anchor = avatarFeet();
    if (occupied_ && occupied_->activity == Activity::Sleep)
        anchor += QPointF(-20, 32) * poseBlend();
    return {std::clamp(anchor.x() - w / 2, sceneBounds.left() + 5, sceneBounds.right() - 5 - w),
            std::clamp(anchor.y() - 72 + slide, 5., sceneBounds.bottom() - 20), w, 15};
}
// Paint room layers, the avatar and the current interaction cues.
void ApartmentCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const auto transform = sceneTransform();
    const auto visible = transform.inverted().mapRect(QRectF(rect()));
    p.setTransform(transform);
    p.setClipRect(visible);
    p.setRenderHint(QPainter::Antialiasing);
    const auto& room = sceneFor(state_.location);
    // Polymorphism: sceneFor returns a RoomScene reference, and the active room supplies its painting.
    room.paint(p, state_, seconds_, dogTime_, avatarFeet());
    for (const auto& door : room.exits())
        paintDoor(p, door);
    // Give the ending animation control of the remaining scene.
    if (state_.gameOver()) {
        WindowEnding::paint(p, state_, look_, launchFrom_, endingTime_);
        return;
    }
    // Mark the destination of an active walking route.
    if (destination_ == "Walking" && !route_.empty()) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 240, 195, 180), 1.3));
        p.drawEllipse(route_.back(), 4, 2);
    }
    // Show the interaction available near the avatar.
    if (auto hit = nearbyInteraction()) {
        p.setBrush(hit->inReach ? QColor(250, 207, 109, 74) : QColor(250, 207, 109, 32));
        p.setPen(QPen(hit->inReach ? QColor("#fff1b2") : QColor("#d2ac69"), hit->inReach ? 1.65 : 1.05));
        p.drawRect(hit->floor);
    }
    const auto pose =
        occupied_ && state_.activity == Activity::Idle ? occupied_->activity : state_.activity;
    const double contact = poseBlend();
    drawAvatar(p, avatarFeet(), look_, pose, seconds_, distance_ * 0.20, gait_, facing_,
               seatedPose(pose) ? contact : 0., pose == Activity::Sleep ? contact : 0.);
    room.paintForeground(p, pose, contact);
    if (state_.location == Location::Apartment) {
        const double darkness = state_.powerOn ? std::clamp(wakeTime_ / 0.7, 0., 1.) : 1.;
        if (darkness > 0)
            p.fillRect(visible, QColor(29, 43, 77, qRound(110 * darkness)));
    } else if (state_.location == Location::Courtyard && DayCycle::isNight(state_.minuteOfDay)) {
        p.fillRect(visible, QColor(18, 30, 60, 108));
    }
    p.setOpacity(0.7 + 0.3 * std::clamp((seconds_ - changedAt_) / 0.16, 0., 1.));
    const QRectF b = bubbleRect();
    p.setBrush(QColor("#ffedc9"));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(b, 7, 7);
    p.setFont(labelFont(9));
    p.setPen(QColor("#243b40"));
    p.drawText(b, Qt::AlignCenter, bubble_);
}

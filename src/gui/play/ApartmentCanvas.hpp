#pragma once
#include "WorldController.hpp"
#include "rooms/RoomScene.hpp"
#include "Avatar.hpp"
#include <QElapsedTimer>
#include <QSet>
#include <QWidget>
#include <deque>
#include <optional>
#include <variant>

// Keep room input, walking, animation and interaction prompts in one widget.
class ApartmentCanvas final : public QWidget {
    Q_OBJECT
public:
    ApartmentCanvas(WorldController* controller, Appearance look);
    QString description() const;
    // Expose the avatar's standing position in logical room coordinates.
    QPointF position() const { return feet_; }
    QRectF bubbleRect() const;
    QTransform sceneTransform() const;
signals:
    void footstep();
    void consoleRequested();
    void endingFinished();
    void promptChanged(const QString& text);

protected:
    void mousePressEvent(QMouseEvent*) override;
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void keyReleaseEvent(QKeyEvent*) override;
    void focusOutEvent(QFocusEvent*) override;

private:
    // Pair a station or door with its clickable area, prompt and reach status.
    struct Interaction {
        QRectF floor;
        QString verb;
        std::variant<Station, Door> target;
        bool inReach;
    };

    // Station and doorway selection (Interaction.cpp).
    std::optional<Interaction> nearbyInteraction() const;
    Station dogStation() const;
    void interact();
    void choose(QPointF point);
    void finishRoute();
    void useStation(const Station&);
    void clearRoute();

    // Walking, furniture poses and frame timing (Movement.cpp).
    void frame();
    void advanceMotion(double dt);
    QPointF avatarFeet() const;
    double poseBlend() const;

    // Player feedback and painting (ApartmentCanvas.cpp).
    void refreshBubble();
    QString activityText() const;

    WorldController* controller_;
    Appearance look_;
    WorldSnapshot state_;
    QPointF feet_{240, 211}, facing_{1, 0};
    QSet<int> keys_;
    QTimer frames_;
    QElapsedTimer elapsed_;
    double seconds_ = 0, dogTime_ = 0, distance_ = 0, speed_ = 0, changedAt_ = 0, deniedUntil_ = 0;
    double gait_ = 0, poseProgress_ = 0, wakeTime_ = 0;
    std::optional<Station> occupied_;
    double endingTime_ = 0;
    QPointF launchFrom_{240, 211};
    bool playing_ = false;
    std::deque<QPointF> route_;
    std::optional<Station> station_;
    std::optional<Door> door_;
    QString destination_, bubble_, denied_;
};

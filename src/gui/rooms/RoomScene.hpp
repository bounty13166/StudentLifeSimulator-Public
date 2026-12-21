#pragma once
#include "World.hpp"
#include <QPainter>
#include <vector>

// RoomScene

inline const QRectF sceneBounds{-20, 0, 520, 324};

// Tie a furniture obstacle to its approach point, avatar pose and activity.
struct Station {
    Activity activity;
    QString prompt;
    QRectF obstacle;
    QPointF approach;
    QRectF usableFloor;
    QPointF poseFeet;
    double facingX;
};
// Describe an exit, its threshold and its destination.
struct Door {
    Location destination;
    QRectF threshold;
    QPointF arrival;
    QRectF sill() const;
    QPointF outwardDirection() const;
};
// Define the painting, navigation and interaction interface shared by all rooms.
class RoomScene {
public:
    virtual ~RoomScene() = default;
    virtual QString name() const = 0;
    // Inset the default walkable floor from the room's scene bounds.
    virtual QRectF floorBounds() const { return sceneBounds.adjusted(9, 131, -9, -9); }
    virtual void paint(QPainter&, const WorldSnapshot&, double seconds, double dogSeconds,
                       QPointF player) const = 0;
    // Allow rooms to omit a foreground layer over the avatar.
    virtual void paintForeground(QPainter&, Activity, double) const {}
    virtual const std::vector<Station>& stations() const = 0;
    virtual const std::vector<Door>& exits() const = 0;
};
QPointF dogPosition(double seconds);
const RoomScene& sceneFor(Location location);

// Rooms

// Supply the apartment's scenery, furniture and exits.
class Home final : public RoomScene {
public:
    QString name() const override;
    void paintForeground(QPainter& p, Activity pose, double amount) const override;
    void paint(QPainter& p, const WorldSnapshot& s, double time, double, QPointF) const override;
    const std::vector<Station>& stations() const override;
    const std::vector<Door>& exits() const override;
};

// Supply the university's classroom stations and exit.
class University final : public RoomScene {
public:
    QString name() const override;
    void paint(QPainter& p, const WorldSnapshot& state, double t, double, QPointF player) const override;
    const std::vector<Station>& stations() const override;
    const std::vector<Door>& exits() const override;
};

// Supply the courtyard's outdoor activities, floor and exit.
class Courtyard final : public RoomScene {
public:
    QString name() const override;
    QRectF floorBounds() const override;
    void paint(QPainter& p, const WorldSnapshot& state, double t, double dogTime,
               QPointF player) const override;
    const std::vector<Station>& stations() const override;
    const std::vector<Door>& exits() const override;
};

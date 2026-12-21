#pragma once
#include "World.hpp"
#include <QObject>
#include <map>

class QSoundEffect;
class WorldController;
class ApartmentCanvas;

// Coordinate room ambience, activity sounds and alternating footsteps.
class RoomAudio final : public QObject {
public:
    RoomAudio(WorldController* controller, ApartmentCanvas* canvas);
    void setMuted(bool muted);
private:
    void refresh();
    void selectLoop(QString& previous, const QString& next);
    WorldSnapshot state_;
    bool playing_ = false;
    bool muted_ = false;
    bool rightFoot_ = false;
    QString ambience_, activity_;
    std::map<QString, QSoundEffect*> cues_;
};

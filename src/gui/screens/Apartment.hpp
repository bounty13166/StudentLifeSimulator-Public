#pragma once
#include "play/Avatar.hpp"
#include <QWidget>

class WorldController;
class RoomAudio;

// Combine the playable room with its status display and activity controls.
class Apartment final : public QWidget {
    Q_OBJECT
public:
    Apartment(WorldController* controller, Appearance look);
    void setSoundMuted(bool muted);
signals:
    void consoleRequested();
private:
    RoomAudio* audio_;
};

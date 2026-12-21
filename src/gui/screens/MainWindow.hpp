#pragma once
#include "play/Avatar.hpp"
#include <QWidget>
#include <functional>
#include <QMainWindow>

// NewGame

QString appearanceSettingsFile();
// Collect the player's appearance before creating the apartment screen.
class NewGame final : public QWidget {
public:
    explicit NewGame(std::function<void(Appearance)> start);
};

// ConsoleScreen

struct Appearance;

// Hosts the apartment console. Pistachio owns its own menu, gameplay and pause controls.
class ConsoleScreen final : public QWidget {
    Q_OBJECT
public:
    explicit ConsoleScreen(Appearance look);

signals:
    // Notify the host window when the player leaves the embedded game.
    void finished();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

// MainWindow

struct WorldSnapshot;
// Give the simulation's dock panels a shared refresh interface.
class Panel : public QWidget {
public:
    using QWidget::QWidget;
    virtual void refresh(const WorldSnapshot&) = 0;
};

struct Appearance;
class Apartment;
class WorldController;
class QStackedWidget;

// Coordinate the setup screen, apartment, console and dock panels.
class MainWindow final : public QMainWindow {
public:
    MainWindow();
private:
    void openConsole(QStackedWidget* screens, Apartment* apartment, WorldController* controller, const Appearance& look);
};

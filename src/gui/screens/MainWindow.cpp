#include "MainWindow.hpp"
#include <QApplication>
#include <QPainterPath>
#include <QButtonGroup>
#include <QElapsedTimer>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include "play/Avatar.hpp"
#include <pistachio/Game.hpp>
#include <QCoreApplication>
#include <QEvent>
#include <QFileInfo>
#include <QProgressBar>
#include <exception>
#include <QStackedWidget>
#include <QToolButton>
#include <QKeySequence>
#include "Apartment.hpp"
#include "WorldController.hpp"
#include <QDockWidget>
#include <QComboBox>
#include <QFormLayout>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <map>
#include <optional>

// NewGame

// Locate the file used to remember the selected appearance.
QString appearanceSettingsFile() {
    return QCoreApplication::applicationFilePath() + ".appearance.ini";
}
namespace {
// Preview the chosen colors on the student before play begins.
class Preview final : public QWidget {
public:
    Appearance look;
    // Configure the appearance preview widget.
    Preview() {
        setMinimumSize(240, 245);
        time.start();
        connect(&timer, &QTimer::timeout, this, [this] { update(); });
        timer.start(16);
    }
    // Paint the preview scene and the customized avatar.
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(width() / 2., height() * 0.78);
        QPainterPath arch;
        arch.moveTo(-108, 19);
        arch.lineTo(-108, -76);
        arch.cubicTo(-108, -205, 108, -205, 108, -76);
        arch.lineTo(108, 19);
        arch.closeSubpath();
        QLinearGradient sky(0, -176, 0, 19);
        sky.setColorAt(0, QColor("#86b9bb"));
        sky.setColorAt(1, QColor("#ffdfac"));
        p.fillPath(arch, sky);
        p.save();
        p.setClipPath(arch);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#ffe4ac"));
        p.drawEllipse(QPointF(53, -119), 18, 18);
        p.setBrush(QColor("#c4937c"));
        for (int i = 0; i < 13; ++i) {
            double y = -40 - i * 17 % 34;
            p.drawRoundedRect(QRectF(-119. + i * 19, y, 24, 100), 2, 2);
        }
        p.setBrush(QColor("#779393"));
        p.drawEllipse(QPointF(-74, -53), 18, 17);
        p.drawRect(QRectF(-92, -53, 36, 80));
        p.drawRoundedRect(QRectF(67, -91, 6, 100), 3, 3);
        p.drawRoundedRect(QRectF(64, -83, 12, 4), 2, 2);
        p.setBrush(QColor("#d3af88"));
        p.drawEllipse(QRectF(-160, -17, 320, 77));
        p.restore();
        p.setPen(QPen(QColor("#bb9a70"), 2));
        p.setBrush(Qt::NoBrush);
        p.drawPath(arch);
        p.scale(3.2, 3.2);
        drawAvatar(p, {}, look, Activity::Idle, time.elapsed() / 1000., 0, 0, {1, 0});
    }

private:
    QElapsedTimer time;
    QTimer timer;
};
}
// Build the appearance choices and the controls for starting a session.
NewGame::NewGame(std::function<void(Appearance)> start) {
    auto* outer = new QVBoxLayout(this);
    outer->setAlignment(Qt::AlignCenter);
    auto* title = new QLabel("StudentLifeSimulator");
    title->setObjectName("heading");
    title->setStyleSheet("font-size:30px;font-weight:600;color:#f5dfb5;");
    outer->addWidget(title, 0, Qt::AlignHCenter);
    auto* preview = new Preview;
    preview->setObjectName("appearancePreview");
    outer->addWidget(preview);
    auto* options = new QWidget;
    auto* form = new QVBoxLayout(options);
    QSettings prefs(appearanceSettingsFile(), QSettings::IniFormat);
    // Create a color palette linked to a saved appearance setting.
    auto palette = [&](QString label, QString key, QStringList colors, QStringList names,
                       QColor Appearance::* field) {
        form->addWidget(new QLabel(label));
        auto* row = new QHBoxLayout;
        form->addLayout(row);
        auto* group = new QButtonGroup(this);
        auto selected = prefs.value(key, (preview->look.*field).name()).toString();
        if (!colors.contains(selected))
            selected = colors.first();
        // Create one named, selectable button for each color in the palette.
        for (int i = 0; i < colors.size(); ++i) {
            auto color = colors[i];
            auto* b = new QPushButton;
            b->setFixedSize(40, 35);
            b->setCheckable(true);
            b->setAccessibleName(label + " " + names[i]);
            b->setToolTip(names[i]);
            group->addButton(b);
            row->addWidget(b);
            b->setStyleSheet(
                QString(
                    "QPushButton{background:%1;border:3px solid #304153;border-radius:12px;padding:0;} QPushButton:checked{border-color:white;} QPushButton:focus{border-style:dashed;}")
                    .arg(color));
            // Apply the selected swatch to the live preview.
            connect(b, &QPushButton::toggled, preview, [=](bool on) {
                if (on) {
                    preview->look.*field = QColor(color);
                    preview->update();
                }
            });
            b->setChecked(color == selected);
        }
    };
    palette("Skin tone", "skin", {"#f2c9a5", "#dda782", "#b97955", "#986242", "#73492f", "#503429"},
            {"Ivory", "Sand", "Copper", "Umber", "Walnut", "Ebony"}, &Appearance::skin);
    palette("T-shirt", "shirt", {"#db9954", "#538f80", "#7368a4", "#cc6763", "#5985a9", "#d6d4be"},
            {"Saffron", "Teal", "Violet", "Coral", "Blue", "Linen"}, &Appearance::shirt);
    auto* go = new QPushButton("Start");
    form->addWidget(go);
    outer->addWidget(options);
    options->hide();
    auto* next = new QPushButton("New Game");
    outer->addWidget(next);
    next->setFocus();
    for (auto* action : {next, go})
        action->setStyleSheet(
            "QPushButton{background:#e5bb77;color:#263338;border:2px solid #e5bb77;border-radius:8px;padding:8px;font-weight:bold;} QPushButton:hover,QPushButton:focus{background:#f4cd8d;border-color:white;}");
    // Advance from the first setup view.
    connect(next, &QPushButton::clicked, this, [=] {
        next->hide();
        title->setText("Choose your student");
        options->show();
        options->findChild<QPushButton*>()->setFocus();
    });
    // Save both colors and start play with the selected appearance.
    connect(go, &QPushButton::clicked, this, [=] {
        QSettings settings(appearanceSettingsFile(), QSettings::IniFormat);
        settings.setValue("skin", preview->look.skin.name());
        settings.setValue("shirt", preview->look.shirt.name());
        start(preview->look);
    });
}

// ConsoleScreen

// Build the return control and loading view for the embedded platform game.
ConsoleScreen::ConsoleScreen(Appearance look) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 6, 8, 8);
    auto* back = new QPushButton(tr("Back to apartment"));
    auto* header = new QHBoxLayout;
    header->addWidget(back);
    auto* activity = new QLabel(tr("Playing Escape from Pistachio"));
    activity->setAccessibleName(tr("Current activity"));
    header->addWidget(activity);
    header->addStretch();
    layout->addLayout(header);
    connect(back, &QPushButton::clicked, this, &ConsoleScreen::finished);

    // Keep the player informed while the game widget is being created.
    auto* loading = new QWidget;
    auto* center = new QVBoxLayout(loading);
    center->setAlignment(Qt::AlignCenter);
    auto* message = new QLabel(tr("Loading Escape from Pistachio…"));
    message->setAlignment(Qt::AlignCenter);
    message->setWordWrap(true);
    center->addWidget(message);
    auto* progress = new QProgressBar;
    progress->setRange(0, 0);
    progress->setMaximumWidth(270);
    center->addWidget(progress, 0, Qt::AlignHCenter);
    layout->addWidget(loading, 1);

    // Paint the transition before the game creates its Qt textures and sound resources.
    QTimer::singleShot(180, this, [=] {
        if (isHidden())
            return;
        try {
            const auto root = QFileInfo(QCoreApplication::applicationDirPath()).filesystemFilePath();
            auto* game = new pistachio::Game(root / "pistachio", this, look.skin, look.shirt);
            game->setObjectName("pistachioGame");
            game->setAccessibleName(tr("Escape from Pistachio"));
            game->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
            game->installEventFilter(this);
            loading->hide();
            layout->addWidget(game, 1);
            game->show();
            game->setFocus();
        } catch (const std::exception& error) {
            progress->hide();
            message->setText(tr("Could not load Escape from Pistachio.\n%1")
                                 .arg(QString::fromUtf8(error.what())));
            back->setFocus();
        }
    });
}

// Return to the apartment when the embedded game closes.
bool ConsoleScreen::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::Close)
        emit finished(); // Pistachio's own Quit action closes its embedded widget.
    return QWidget::eventFilter(watched, event);
}

// MainWindow

namespace {
// Show a summary of the student's current world state.
class DashboardPanel final : public Panel {
public:
    // Lay out the dashboard's summary fields.
    DashboardPanel() {
        auto* layout = new QVBoxLayout(this);
        name_.setObjectName("heading");
        layout->addWidget(&name_);
        layout->addWidget(&elapsed_);
    }
    // Refresh the dashboard from the latest snapshot.
    void refresh(const WorldSnapshot& state) override {
        name_.setText(QString::fromStdString(state.studentName));
        elapsed_.setText(tr("Elapsed time   %1 h %2 min")
                             .arg(state.ticks * DayCycle::minutesPerTick / 60)
                             .arg(state.ticks * DayCycle::minutesPerTick % 60));
    }

private:
    QLabel name_, elapsed_;
};

// Display each need's value and its change since the previous reading.
class NeedsPanel final : public Panel {
public:
    // Set the spacing between need rows in this panel.
    NeedsPanel() : rows_(this) { rows_.setVerticalSpacing(10); }
    // Create missing meter rows and update their readings.
    void refresh(const WorldSnapshot& state) override {
        if (lastMinute_ == state.ticks)
            return;
        lastMinute_ = state.ticks;
        for (const auto& need : state.needs) {
            auto [it, added] = readings_.try_emplace(need.id);
            auto& reading = it->second;
            if (added) {
                reading.label = new QLabel(this);
                rows_.addRow(QString::fromStdString(need.name), reading.label);
            }
            QString text = QString::number(need.value, 'f', 2);
            // Show a signed change once a previous reading exists.
            if (!added) {
                const double delta = need.value - reading.previous;
                text += QString("   (%1%2)").arg(delta > 0 ? "+" : "").arg(delta, 0, 'f', 2);
            }
            reading.label->setText(text);
            reading.previous = need.value;
        }
    }

private:
    // Keep the label and its previous numeric reading together.
    struct Reading {
        QLabel* label = nullptr;
        double previous = 0;
    };
    std::map<std::string, Reading> readings_;
    QFormLayout rows_;
    std::optional<std::uint64_t> lastMinute_;
};

// Display the simulation's event history.
class EventLogPanel final : public Panel {
public:
    // Create the read-only event log.
    EventLogPanel() {
        auto* layout = new QVBoxLayout(this);
        log_.setReadOnly(true);
        log_.setMaximumBlockCount(1000);
        log_.setPlaceholderText(tr("No events yet"));
        layout->addWidget(&log_);
    }
    // Keep the event history independent of routine state refreshes.
    void refresh(const WorldSnapshot&) override {}
    // Append a timestamped world event to the log.
    void append(const WorldEvent& event) {
        log_.appendPlainText(
            tr("Tick %1   %2").arg(event.minute).arg(QString::fromStdString(event.message)));
    }

private:
    QPlainTextEdit log_;
};

// Expose the simulation's clock and playback controls.
class TimeControlPanel final : public Panel {
public:
    // Wire speed, single-step, play and pause controls to the controller.
    explicit TimeControlPanel(WorldController* controller) {
        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(8, 2, 8, 3);
        step_.setAccessibleName(tr("Next Tick"));
        step_.setText(tr("Advance 15 min"));
        layout->addWidget(&status_);
        layout->addStretch();
        speed_.setAccessibleName(tr("Playback speed"));
        for (int rate : {1, 5, 20})
            speed_.addItem(tr("%1x").arg(rate), rate);
        // Change the controller rate when the player selects a different speed.
        connect(&speed_, &QComboBox::currentIndexChanged, this, [this, controller](int index) {
            controller->setPlaybackRate(speed_.itemData(index).toInt());
        });
        layout->addWidget(new QLabel(tr("Speed")));
        layout->addWidget(&speed_);
        layout->addWidget(&step_);
        layout->addWidget(&play_);
        layout->addWidget(&pause_);
        connect(&step_, &QPushButton::clicked, controller, &WorldController::nextTick);
        connect(&play_, &QPushButton::clicked, controller, &WorldController::play);
        connect(&pause_, &QPushButton::clicked, controller, &WorldController::pause);
        connect(controller, &WorldController::playingChanged, this, &TimeControlPanel::setPlaying);
        setPlaying(false);
    }
    // Synchronize time controls with the current state of the run.
    void refresh(const WorldSnapshot& state) override {
        speed_.setEnabled(!state.gameOver());
        if (state.gameOver()) {
            step_.setEnabled(false);
            play_.setEnabled(false);
            pause_.setEnabled(false);
            status_.setText(tr("Game over"));
        }
    }

private:
    // Enable play and pause according to the clock's running state.
    void setPlaying(bool playing) {
        step_.setEnabled(!playing);
        play_.setEnabled(!playing);
        pause_.setEnabled(playing);
        status_.setText(playing ? tr("Playing") : tr("Paused"));
    }
    QComboBox speed_;
    QLabel status_;
    QPushButton step_{"Next Tick"}, play_{"Play"}, pause_{"Pause"};
};
}

// Build the main window, its dock panels and the new-game flow.
MainWindow::MainWindow() {
    setDockOptions(QMainWindow::AnimatedDocks);
    setWindowTitle("StudentLifeSimulator");
    resize(900, 708);
    auto* view = menuBar()->addMenu("&View");
    auto* brand = new QLabel(tr("StudentLifeSimulator"));
    brand->setObjectName("brand");
    menuBar()->setCornerWidget(brand, Qt::TopLeftCorner);
    auto* display = new QAction(tr("Full screen"), this);
    display->setShortcut(QKeySequence(Qt::Key_F11));
    display->setAutoRepeat(false);
    addAction(display);
    auto* toggle = new QToolButton;
    toggle->setDefaultAction(display);
    toggle->setToolButtonStyle(Qt::ToolButtonTextOnly);
    toggle->setObjectName("displayMode");
    menuBar()->setCornerWidget(toggle, Qt::TopRightCorner);
    // Toggle full screen and restore the previous window mode on return.
    connect(display, &QAction::triggered, this, [this, display, maximized = false]() mutable {
        if (isFullScreen()) {
            if (maximized) showMaximized(); else showNormal();
        } else {
            maximized = isMaximized();
            showFullScreen();
        }
        display->setText(isFullScreen() ? tr("Windowed") : tr("Full screen"));
    });
    view->setEnabled(false);
    auto* controller = new WorldController(this);
    // Create a dock and subscribe its panel to world updates.
    auto dock = [&](const QString& name, Qt::DockWidgetArea area, Panel* panel) {
        auto* window = new QDockWidget(name, this);
        window->setObjectName(name);
        if (name == "Time Control") {
            window->setWindowTitle(tr("Playback"));
            auto* edge = new QWidget;
            edge->setFixedHeight(1);
            window->setTitleBarWidget(edge);
            window->setFeatures(QDockWidget::NoDockWidgetFeatures);
        }
        panel->setObjectName("card");
        panel->setAttribute(Qt::WA_StyledBackground);
        window->setWidget(panel);
        connect(controller, &WorldController::changed, panel, &Panel::refresh);
        panel->refresh(controller->snapshot());
        addDockWidget(area, window);
        view->addAction(window->toggleViewAction());
        window->hide();
    };
    dock("Dashboard", Qt::LeftDockWidgetArea, new DashboardPanel);
    dock("Needs", Qt::LeftDockWidgetArea, new NeedsPanel);
    auto* log = new EventLogPanel;
    connect(controller, &WorldController::eventOccurred, log, &EventLogPanel::append);
    dock("Event Log", Qt::RightDockWidgetArea, log);
    dock("Time Control", Qt::BottomDockWidgetArea, new TimeControlPanel(controller));
    // Switch from appearance selection to the playable apartment.
    setCentralWidget(new NewGame([this, controller, view](Appearance look) {
        auto* screens = new QStackedWidget;
        auto* apartment = new Apartment(controller, look);
        auto* mute = view->addAction(tr("Mute student-life sounds"));
        mute->setCheckable(true);
        connect(mute, &QAction::toggled, apartment, &Apartment::setSoundMuted);
        screens->addWidget(apartment);
        screens->setFocusProxy(apartment);
        setCentralWidget(screens);
        connect(apartment, &Apartment::consoleRequested, this, [this, screens, apartment, controller, look] {
            openConsole(screens, apartment, controller, look);
        });
        view->setEnabled(true);
        findChild<QDockWidget*>("Time Control")->show();
        centralWidget()->setFocus();
        controller->play();
    }));
}

// Pause apartment play and give the embedded console its own screen.
void MainWindow::openConsole(QStackedWidget* screens, Apartment* apartment, WorldController* controller, const Appearance& look) {
    if (screens->currentWidget() != apartment)
        return;

    controller->pause();
    if (controller->snapshot().gameOver())
        return;

    QList<QDockWidget*> openDocks;
    for (auto* dock : findChildren<QDockWidget*>()) {
        // Remember which docks to restore when the player leaves the console.
        if (dock->isVisible()) {
            openDocks.append(dock);
            dock->hide();
        }
    }
    menuBar()->actions().first()->setEnabled(false);
    auto* console = new ConsoleScreen(look);
    screens->addWidget(console);
    screens->setCurrentWidget(console);
    // Restore the apartment view and its controls when the console closes.
    connect(console, &ConsoleScreen::finished, this, [=] {
        if (screens->currentWidget() != console)
            return;
        screens->setCurrentWidget(apartment);
        screens->removeWidget(console);
        console->deleteLater();
        menuBar()->actions().first()->setEnabled(true);
        for (auto* dock : openDocks)
            dock->show();
        apartment->setFocus();
        controller->play();
    });
}

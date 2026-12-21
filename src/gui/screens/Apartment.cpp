#include "Apartment.hpp"
#include "Coursework.hpp"
#include "play/RoomAudio.hpp"
#include "play/ApartmentCanvas.hpp"
#include <QBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QFrame>
#include <algorithm>

namespace {
// Choose a short activity description for the apartment HUD.
QString activityNote(const WorldSnapshot& state, const QString& movement) {
    switch (state.activity) {
    case Activity::Study: return {};
    case Activity::Chat: return QStringLiteral("On the phone with Hla");
    case Activity::Eat: return QStringLiteral("Eating a bowl of koshary");
    case Activity::Sleep: return QStringLiteral("Sleeping under the covers");
    case Activity::Relax: return QStringLiteral("Taking a breather on the courtyard bench");
    case Activity::Football: return QStringLiteral("Playing football in the yard");
    case Activity::PetDog: return QStringLiteral("Giving the courtyard dog a scratch");
    case Activity::Gaming: return QStringLiteral("Playing Escape from Pistachio");
    case Activity::SitExam: return QStringLiteral("At the exam desk. Papers arrive at 09:45.");
    case Activity::WriteExam: return {};
    case Activity::Idle:
        if (movement.startsWith("Walking") || movement == "Waking up" || movement == "Sleeping")
            return movement;
        return QStringLiteral("Taking a break");
    }
    return {};
}
}

// Build the room view, status displays and activity overlays.
Apartment::Apartment(WorldController* controller, Appearance look) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 4, 8, 6);
    layout->setSpacing(5);
    auto* canvas = new ApartmentCanvas(controller, look);

    audio_ = new RoomAudio(controller, canvas);
    connect(canvas, &ApartmentCanvas::consoleRequested, this, &Apartment::consoleRequested);
    setFocusProxy(canvas);
    auto* hud = new QVBoxLayout;
    layout->addLayout(hud);
    hud->setContentsMargins(8, 3, 8, 3);
    auto* header = new QHBoxLayout;
    // Create matching labels for the status indicators.
    auto chip = [&](const QString& name) {
        auto* label = new QLabel;
        label->setAccessibleName(name);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
        label->setStyleSheet(
            "color:#f1e5cc;font-size:15px;font-weight:600;padding:4px 8px;");
        header->addWidget(label);
        return label;
    };
    auto* clock = chip(tr("Game clock"));
    auto* location = chip(tr("Current location"));
    header->addStretch();
    auto* sleep = chip(tr("Night sleep hours"));
    hud->addLayout(header);

    auto* book = new StudyBook(controller);
    layout->addWidget(book, 0, Qt::AlignHCenter);
    book->hide();
    auto* alert = new QLabel;
    alert->setWordWrap(true);
    alert->setAlignment(Qt::AlignCenter);
    alert->setAttribute(Qt::WA_TransparentForMouseEvents);
    alert->setStyleSheet(
        "background:#772f26;color:white;border:2px solid #ffcb81;border-radius:6px;font-size:18px;font-weight:bold;padding:6px;");
    auto* notices = new QVBoxLayout(canvas);
    notices->setContentsMargins(8, 3, 8, 0);
    notices->setAlignment(Qt::AlignTop);
    notices->addWidget(alert);
    auto* activity = new QLabel;
    activity->setObjectName("activityTab");
    activity->setAccessibleName(tr("Current activity"));
    activity->setWordWrap(true);
    activity->setMaximumWidth(370);
    activity->setAttribute(Qt::WA_TransparentForMouseEvents);
    activity->setStyleSheet("background:#183a39;color:#fff1d0;padding:5px 10px;border-radius:6px;");
    notices->addWidget(activity, 0, Qt::AlignLeft);
    auto* paper = new ExamPaper(controller);
    notices->addWidget(paper, 0, Qt::AlignHCenter);
    layout->addWidget(canvas, 1);
    auto* strip = new QFrame;
    strip->setStyleSheet(
        "QFrame#stats {background:#203b37;border:1px solid #426057;border-radius:10px;} QLabel{color:#e4e9ee;}");
    strip->setObjectName("stats");
    auto* meters = new QHBoxLayout(strip);
    meters->setContentsMargins(12, 6, 12, 8);
    meters->setSpacing(16);
    // Associate a need reading with its display widgets.
    struct Meter {
        std::string id;
        QLabel* value;
        QProgressBar* bar;
    };
    std::vector<Meter> stats;
    const QColor colors[] = {"#e8b761", "#e99975", "#79c5af", "#d589a1"};
    // Build a labeled meter for each need in the initial snapshot.
    for (const auto& need : controller->snapshot().needs) {
        auto* column = new QVBoxLayout;
        auto* labels = new QHBoxLayout;
        auto* name = new QLabel(need.id == "hunger" ? tr("Hunger") : QString::fromStdString(need.name));
        auto* value = new QLabel;
        labels->addWidget(name);
        labels->addStretch();
        labels->addWidget(value);
        auto* bar = new QProgressBar;
        bar->setRange(0, 100);
        bar->setTextVisible(false);
        bar->setFixedHeight(7);
        bar->setAccessibleName(name->text());
        const auto color = colors[stats.size()].name();
        bar->setStyleSheet(
            QString(
                "QProgressBar{background:#39534a;border:0;border-radius:3px;} QProgressBar::chunk{background:%1;border-radius:3px;}")
                .arg(color));
        column->addLayout(labels);
        column->addWidget(bar);
        meters->addLayout(column, 1);
        stats.push_back({need.id, value, bar});
    }
    layout->addWidget(strip);
    auto* footer = new QHBoxLayout;
    auto* status = new QLabel;
    footer->addWidget(status);
    footer->addStretch();
    auto* result = new QLabel;
    footer->addWidget(result);
    auto* retry = new QPushButton(tr("Play again"));
    footer->addWidget(retry);
    // Restart the simulation when the player chooses to retry.
    connect(retry, &QPushButton::clicked, controller, [controller] {
        controller->restart();
        controller->play();
    });
    // Reveal the retry control after the ending has played.
    connect(canvas, &ApartmentCanvas::endingFinished, retry, [retry] {
        retry->show();
        retry->setFocus();
    });
    retry->hide();
    layout->addLayout(footer);
    connect(canvas, &ApartmentCanvas::promptChanged, status, &QLabel::setText);
    // Refresh the activity label using the avatar's movement description.
    auto updateActivity = [activity, canvas](const WorldSnapshot& s) {
        const auto note = activityNote(s, canvas->accessibleDescription());
        activity->setText(note);
        const int width = std::min(310, activity->fontMetrics().horizontalAdvance(note) + 28);
        activity->setFixedWidth(width);
        activity->setFixedHeight(std::max(activity->sizeHint().height(), activity->heightForWidth(width)));
        activity->setVisible(!s.gameOver() && !note.isEmpty());
    };
    connect(canvas, &ApartmentCanvas::promptChanged, this, [=] { updateActivity(controller->snapshot()); });
    // Update the meters, clock and activity overlays from one world snapshot.
    auto refresh = [=](const WorldSnapshot& s) {
        // Format accumulated minutes for the time display.
        auto hours = [](int mins) {
            return QString("%1h %2m").arg(mins / 60).arg(mins % 60, 2, 10, QChar('0'));
        };
        // Match each meter to its need by ID before updating the bar and label.
        for (const auto& meter : stats) {
            const auto it = std::find_if(s.needs.begin(), s.needs.end(),
                                         [&](const NeedReading& n) { return n.id == meter.id; });
            if (it != s.needs.end()) {
                const int value = qRound(it->value);
                meter.bar->setValue(value);
                meter.value->setText(QString::number(value));
            }
        }
        location->setText(sceneFor(s.location).name());
        sleep->setVisible(s.day > 1);
        sleep->setText(tr("Last night: %1 asleep").arg(hours(s.lastNightSleep)));
        clock->setText(tr("Day %1   %2:%3")
                           .arg(s.day)
                           .arg(s.minuteOfDay / 60, 2, 10, QChar('0'))
                           .arg(s.minuteOfDay % 60, 2, 10, QChar('0')));
        updateActivity(s);
        if (s.ticks == 0 && s.activity == Activity::Idle) book->resetPage();
        book->setVisible(s.activity == Activity::Study && !s.gameOver());
        if (s.activity == Activity::WriteExam && paper->isHidden()) paper->openPaper();
        // Dismiss the exam paper when the writing session ends.
        if (s.activity != Activity::WriteExam && !paper->isHidden()) {
            paper->hide();
            canvas->setFocus();
        }
        QStringList warnings;
        if (!s.gameOver() && DayCycle::isNight(s.minuteOfDay))
            warnings << tr("Get some sleep before 06:00.");
        if (!s.gameOver() && s.exam.result == ExamResult::Upcoming && s.dayTick >= Exam::opens - 5 &&
            s.activity != Activity::WriteExam && s.activity != Activity::SitExam)
            warnings << tr("Take your seat at the university before 18:00.");
        alert->setText(warnings.join("\n"));
        alert->setVisible(!warnings.isEmpty());
        if (!s.gameOver())
            retry->hide();
        // Show the upcoming sitting or the result of the completed exam.
        if (s.exam.result == ExamResult::Upcoming) {
            result->setText(tr("Exam: 3 of 5 to pass"));
        } else if (s.exam.result == ExamResult::Missed) {
            result->setText(tr("Exam missed"));
        } else {
            result->setText(tr("%1   %2/5")
                                .arg(s.exam.result == ExamResult::Passed ? tr("Passed") : tr("Failed"))
                                .arg(s.exam.score));
        }
        status->setText(canvas->description());
    };
    connect(controller, &WorldController::changed, this, refresh);
    refresh(controller->snapshot());
}

// Forward the sound preference to the room audio system.
void Apartment::setSoundMuted(bool muted) {
    audio_->setMuted(muted);
}

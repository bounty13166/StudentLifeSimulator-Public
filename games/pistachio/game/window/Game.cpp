#include "pistachio/Game.hpp"
#include "window/Screens.hpp"
#include "window/Input.hpp"
#include "graphics/Resources.hpp"
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTimer>
#include <stdexcept>

namespace pistachio {
namespace {
// Find the levels directory by checking for the first stage file.
std::filesystem::path levelDirectory(const std::filesystem::path& dataRoot) {
    const auto cwd = std::filesystem::current_path();
    for (const auto& root : {dataRoot, dataRoot / "assets", cwd, cwd / "assets"}) {
        const auto levels = root / "levels";
        if (std::filesystem::is_regular_file(levels / "1.level")) return levels;
    }
    throw std::runtime_error("Level files are missing. Keep the levels folder beside the executable.");
}

// Locate artwork and sound relative to the discovered levels.
std::filesystem::path assetDirectory(const std::filesystem::path& levels) {
    const auto root = levels.parent_path();
    std::error_code error;
    if (std::filesystem::is_directory(root / "assets", error)) return root / "assets";
    if (std::filesystem::is_directory(root / "processed", error) ||
        std::filesystem::is_directory(root / "panoramas", error) ||
        std::filesystem::is_directory(root / "sprites", error) ||
        std::filesystem::is_directory(root / "fonts", error) ||
        std::filesystem::is_directory(root / "audio", error)) return root;
    return std::filesystem::current_path() / "assets";
}
}

// Keep the state stack, resources, input and frame timing inside the game widget.
struct Game::Impl {
    // Load assets after discovering the levels directory.
    explicit Impl(const std::filesystem::path& dataRoot, QColor skin, QColor shirt) : states(levelDirectory(dataRoot)) {
        resources.load(assetDirectory(states.levels()), skin, shirt);
    }

    StateStack states;
    Resources resources;
    Input input;
    QElapsedTimer clock;
    QTimer timer;
    float elapsed{};
};

// Configure keyboard focus and connect the frame timer to the game loop.
Game::Game(std::filesystem::path dataRoot, QWidget* parent, QColor skin, QColor shirt)
    : QWidget(parent), impl_(std::make_unique<Impl>(dataRoot, skin, shirt)) {
    setWindowTitle(QStringLiteral("Escape from Pistachio"));
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    impl_->timer.setTimerType(Qt::PreciseTimer);
    impl_->timer.setInterval(8);
    connect(&impl_->timer, &QTimer::timeout, this, &Game::tick);
}

Game::~Game() = default;

// Request a widget matching the logical game resolution.
QSize Game::sizeHint() const {
    return {static_cast<int>(viewWidth), static_cast<int>(viewHeight)};
}

// Capture game keys, left-button clicks and focus changes.
bool Game::event(QEvent* event) {
    switch (event->type()) {
        case QEvent::ShortcutOverride:
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
            // Claim only the shortcuts and keys used by the game.
            if (Input::usesKey(static_cast<QKeyEvent*>(event)->key())) {
                if (event->type() != QEvent::ShortcutOverride) dispatch(*event);
                event->accept();
                return true;
            }
            break;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::MouseButtonRelease: {
            const auto& mouse = *static_cast<QMouseEvent*>(event);
            // Forward left-button input with its widget coordinates.
            if (mouse.button() == Qt::LeftButton) {
                dispatch(mouse, mouse.position());
                event->accept();
                return true;
            }
            break;
        }
        case QEvent::FocusOut:
            dispatch(*event);
            break;
        default:
            break;
    }
    return QWidget::event(event);
}

// Translate a Qt event and apply any screen transition it causes.
void Game::dispatch(const QEvent& event, QPointF cursor) {
    if (impl_->states.closed()) return;
    if (const auto action = impl_->input.handle(event, RenderSurface::logical(size(), cursor))) {
        try {
            if (impl_->states.handle(*action)) impl_->input.clearTransient();
        } catch (const std::exception& error) {
            qWarning("Escape from Pistachio: %s", error.what());
            close();
            return;
        }
        if (impl_->states.closed()) close();
        else update();
    }
}

// Consume elapsed time in fixed simulation steps before repainting.
void Game::tick() {
    constexpr float fixedStep = 1.f / 120;
    const auto seconds = static_cast<float>(impl_->clock.nsecsElapsed()) / 1'000'000'000.f;
    impl_->clock.restart();
    impl_->elapsed += std::min(seconds, .10f);
    if (impl_->elapsed < fixedStep) return;
    // Run as many whole fixed steps as the accumulated time permits.
    while (impl_->elapsed >= fixedStep) {
        try {
            if (impl_->states.update(fixedStep, impl_->input.sample())) impl_->input.clearTransient();
        } catch (const std::exception& error) {
            qWarning("Escape from Pistachio: %s", error.what());
            close();
            return;
        }
        for (const auto cue : impl_->states.takeSounds()) impl_->resources.play(cue);
        if (impl_->states.closed()) {
            close();
            return;
        }
        impl_->elapsed -= fixedStep;
    }
    update();
}

// Render the current screen stack through a Qt painter.
void Game::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(57, 84, 73));
    RenderSurface surface(painter, size(), impl_->resources);
    impl_->states.render(surface);
}

// Restart frame timing when the game becomes visible.
void Game::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (impl_->states.closed()) {
        QTimer::singleShot(0, this, &QWidget::close);
        return;
    }
    impl_->elapsed = 0;
    impl_->clock.start();
    impl_->timer.start();
}

// Stop the game timer while the widget is hidden.
void Game::hideEvent(QHideEvent* event) {
    impl_->timer.stop();
    QWidget::hideEvent(event);
}
}

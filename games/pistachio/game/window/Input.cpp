#include "window/Input.hpp"
#include <QKeyEvent>
#include <QMouseEvent>

namespace pistachio {
namespace {
constexpr int lastSlot = static_cast<int>(WeaponSlot::Count) - 1;
static_assert(lastSlot < 9);

// Translate a weapon-selection key to its slot index.
int weaponSlot(int key) {
    const int slot = key - Qt::Key_1;
    return slot >= 0 && slot <= lastSlot ? slot : -1;
}
}

// Identify the keys the game should claim from the host window.
bool Input::usesKey(int key) {
    switch (key) {
        case Qt::Key_A: case Qt::Key_D: case Qt::Key_W: case Qt::Key_S:
        case Qt::Key_Left: case Qt::Key_Right: case Qt::Key_Up: case Qt::Key_Down:
        case Qt::Key_L: case Qt::Key_R: case Qt::Key_Shift: case Qt::Key_Escape:
        case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space:
            return true;
        default:
            return weaponSlot(key) >= 0;
    }
}

// Check whether the key is currently held.
bool Input::down(int key) const { return keys_.count(key) != 0; }

// Convert Qt input events into menu actions and gameplay input state.
std::optional<StateInput> Input::handle(const QEvent& event, Vec cursor) {
    // Release held controls and request a pause when focus is lost.
    if (event.type() == QEvent::FocusOut) {
        keys_.clear();
        shiftKeys_.clear();
        mouse_ = false;
        clearTransient();
        return StateInput{Action::FocusLost};
    }
    // Update held keys and queue actions on fresh presses.
    if (event.type() == QEvent::KeyPress || event.type() == QEvent::KeyRelease) {
        const auto& keyEvent = static_cast<const QKeyEvent&>(event);
        const int key = keyEvent.key();
        if (keyEvent.isAutoRepeat() || !usesKey(key)) return {};
        if (event.type() == QEvent::KeyRelease) {
            keys_.erase(key);
            if (key == Qt::Key_Shift) shiftKeys_.erase(keyEvent.nativeScanCode());
            return {};
        }

        keys_.insert(key);
        if (key == Qt::Key_Shift) shiftKeys_.insert(keyEvent.nativeScanCode());
        if (key == Qt::Key_W) jumpPressed_ = true;
        if (key == Qt::Key_L) attackPressed_ = true;
        if (const int slot = weaponSlot(key); slot >= 0) slot_ = slot;
        if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) return StateInput{Action::Confirm};
        if (key == Qt::Key_Escape) return StateInput{Action::Cancel};
        if (key == Qt::Key_R) return StateInput{Action::Restart};
        if (key == Qt::Key_Up || key == Qt::Key_W) return StateInput{Action::Up};
        if (key == Qt::Key_Down || key == Qt::Key_S) return StateInput{Action::Down};
    }
    // Use left-button presses for menu selection and attack input.
    if (event.type() == QEvent::MouseButtonPress || event.type() == QEvent::MouseButtonDblClick ||
        event.type() == QEvent::MouseButtonRelease) {
        if (static_cast<const QMouseEvent&>(event).button() != Qt::LeftButton) return {};
        mouse_ = event.type() != QEvent::MouseButtonRelease;
        if (mouse_) {
            attackPressed_ = true;
            return StateInput{Action::Click, cursor};
        }
    }
    return {};
}

// Combine held movement with the actions queued for this update.
Controls Input::sample() {
    Controls controls;
    controls.move = static_cast<int>(down(Qt::Key_Right) || down(Qt::Key_D)) -
                    static_cast<int>(down(Qt::Key_Left) || down(Qt::Key_A));
    controls.sprint = !shiftKeys_.empty();
    controls.jump = jumpPressed_;
    controls.attack = attackPressed_ || mouse_ || down(Qt::Key_L);
    controls.slot = slot_;
    clearTransient();
    return controls;
}

// Clear one-shot inputs after they are consumed.
void Input::clearTransient() {
    jumpPressed_ = attackPressed_ = false;
    slot_ = -1;
}
}

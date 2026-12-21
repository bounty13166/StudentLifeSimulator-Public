#pragma once
#include "window/Screens.hpp"
#include <QEvent>
#include <optional>
#include <set>

namespace pistachio {
// Track held keys and one-shot actions between Qt events and game updates.
class Input {
public:
    static bool usesKey(int key);
    std::optional<StateInput> handle(const QEvent& event, Vec cursor = {});
    Controls sample();
    void clearTransient();
private:
    bool down(int key) const;
    std::set<int> keys_;
    std::set<quint32> shiftKeys_;
    bool mouse_{}, attackPressed_{}, jumpPressed_{};
    int slot_{-1};
};
}

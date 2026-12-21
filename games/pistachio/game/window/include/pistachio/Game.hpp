#pragma once
#include <QWidget>
#include <QColor>
#include <filesystem>
#include <memory>

namespace pistachio {
// Expose the platform game as a Qt widget for standalone or embedded play.
class Game : public QWidget {
public:
    explicit Game(std::filesystem::path dataRoot, QWidget* parent = nullptr, QColor skin = {}, QColor shirt = {});
    ~Game() override;
    QSize sizeHint() const override;

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void dispatch(const QEvent& event, QPointF cursor = {});
    void tick();

    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}

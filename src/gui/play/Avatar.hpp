#pragma once
#include "World.hpp"
#include <QColor>
#include <QPainter>

// Avatar

// Carry the chosen skin and shirt colors between screens.
struct Appearance {
    QColor skin{"#b97955"};
    QColor shirt{"#db9954"};
};
bool seatedPose(Activity activity);
void drawAvatar(QPainter& p, QPointF feet, const Appearance& look, Activity activity, double time,
                double stride, double walking, QPointF facing, double seated = -1, double reclining = -1);

void drawBystander(QPainter& painter, QPointF feet, QColor shirt, QColor skin, double phase,
                   bool left = false, bool seated = false);

// WindowEnding

// Share the ending animation's timing, result text and painter.
namespace WindowEnding {
constexpr double duration = 2.8;
QString scoreText(const WorldSnapshot& state);
QString reason(const WorldSnapshot& state);
void paint(QPainter& painter, const WorldSnapshot& state, const Appearance& look, QPointF start,
           double time);
}

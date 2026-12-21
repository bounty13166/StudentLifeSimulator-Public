#include "Avatar.hpp"
#include <cmath>
#include <QPainterPath>
#include <algorithm>

// Avatar

// Identify activities that use the seated drawing pose.
bool seatedPose(Activity a) {
    return a == Activity::Study || a == Activity::WriteExam || a == Activity::SitExam ||
           a == Activity::Eat || a == Activity::Relax || a == Activity::Gaming || a == Activity::Chat ||
           a == Activity::PetDog;
}

// Draw the student's appearance with limbs positioned for the current activity.
void drawAvatar(QPainter& p, QPointF feet, const Appearance& look, Activity a, double t, double phase,
                double walking, QPointF facing, double seated, double reclining) {
    p.save();
    p.translate(feet);
    p.setPen(Qt::NoPen);
    if (reclining < 0)
        reclining = a == Activity::Sleep ? 1. : 0.;
    p.setBrush(QColor(27, 38, 46, qRound(48 * (1 - reclining))));
    p.drawEllipse(QRectF(-12, -3, 24, 6));
    if (facing.x() < -0.05)
        p.scale(-1, 1);
    const bool back = facing.y() < -0.7 && walking > 0.1;
    const bool write = a == Activity::Study || a == Activity::WriteExam;
    if (seated < 0)
        seated = seatedPose(a) ? 1. : 0.;
    const double wave = std::sin(phase) * walking, breath = std::sin(t * 2.6);
    const double bob = std::cos(2 * phase) * walking * 0.65 + breath * 0.26;
    const QPointF pelvis(-10 * reclining, -16 + 5 * seated + 12 * reclining + bob);
    // Draw a rounded stroke between two joints.
    auto line = [&](QPointF u, QPointF v, double width, QColor c) {
        p.setPen(QPen(c, width, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(u, v);
    };
    // Fill an oval for a body or clothing detail.
    auto oval = [&](QRectF box, QColor c) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(box);
    };
    // Animate the two legs in opposite phases.
    for (int side : {-1, 1}) {
        double s = side * wave;
        QPointF hip = pelvis + QPointF(side * 3, 0);
        QPointF knee(side * 3 + 8 * seated + 2.2 * s - 4 * reclining, -9 + reclining * 5);
        const double lift = std::max(0.0, side * std::cos(phase)) * 1.7 * walking;
        QPointF foot(side * 3 + 6 * seated + 5.5 * s * std::abs(facing.x()),
                     -2 - lift + s * facing.y() * 1.3);
        // Animate the kicking leg during football.
        if (a == Activity::Football && side == 1) {
            const double kick = std::max(0., 1. - std::abs(std::fmod(t * 1.4, 3.) - 2.) * 4.);
            knee += QPointF(4 * kick, -4 * kick);
            foot += QPointF(13 * kick, -9 * kick);
        }
        line(hip, knee, 5, "#374853");
        line(knee, foot, 4.6, "#374853");
        line(foot, foot + QPointF(3, 0), 4, "#f7ddaa");
    }
    p.translate(pelvis);
    p.rotate(-84 * reclining);
    p.translate(0, 16);
    p.setPen(Qt::NoPen);
    p.setBrush(look.shirt);
    p.drawRoundedRect(QRectF(-8, -32, 17, 19), 6, 6);
    line({-4, -30}, {2, -30}, 2, look.shirt.darker(118));
    line({0, -34}, {0, -31}, 6, look.skin);
    oval({-7, -46, 15, 15}, look.skin);
    oval({-8, -48, 16, 9}, "#383439");
    oval({-8, -43, 5, 9}, "#383439");
    oval({-6, -49, 9, 6}, "#383439");
    oval({1, -48, 8, 6}, "#383439");
    // Draw facial features only when the avatar faces the viewer.
    if (!back) {
        oval({4, -40, 1.9, (reclining > 0.7 || std::fmod(t, 3.9) < 0.12) ? 0.65 : 2.2}, "#34343a");
        oval({6, -38, 4, 3}, look.skin);
    } else
        oval({-7, -45, 15, 11}, "#383439");
    const double beat = std::sin(t * 5);
    const double reach = seatedPose(a) ? seated : (a == Activity::Sleep ? reclining : 1.);
    // Position the arms for the current activity and facing direction.
    for (int side : {-1, 1}) {
        const QPointF shoulder(side * 5, -28), restingHand(side * 7 - side * wave * 4.5, -16);
        QPointF hand = restingHand;
        if (a == Activity::Sleep)
            hand = {side * 4. + 2, -27 + breath * 0.4};
        if (write)
            hand = {10.0 + side * 3 + beat * 1.5, -29.0 + side + beat};
        if (a == Activity::Gaming)
            hand = {6.0 + side * 3, -21 + beat};
        if (a == Activity::Chat && side == 1)
            hand = {8, -37};
        if (a == Activity::Eat && side == 1)
            hand = {10, -27 + beat * 6};
        if (a == Activity::PetDog && side == 1)
            hand = {14, -13 + beat * 3};
        if (a == Activity::Relax || a == Activity::SitExam)
            hand = {side * 4. + 4, -15 + breath * 0.5};
        if (a == Activity::Football)
            hand.ry() -= 4 + beat * 2;
        hand = restingHand + (hand - restingHand) * reach;
        QPointF elbow = (shoulder + hand) * 0.5 + QPointF(-2, 3);
        line(shoulder, elbow, 5, look.shirt.darker(side < 0 ? 113 : 100));
        line(elbow, hand, 3.8, look.skin);
        oval({hand.x() - 2, hand.y() - 2, 4.4, 4.4}, look.skin);
    }
    p.setOpacity(p.opacity() * reach);
    if (write)
        line({10 + beat * 1.5, -32 + beat}, {15 + beat * 1.5, -26 + beat}, 1.3, "#374853");
    if (a == Activity::Chat)
        line({9, -39}, {9, -32}, 3, "#334d5e");
    if (a == Activity::Gaming)
        line({3, -21}, {11, -21}, 4, "#334d5e");
    if (a == Activity::Eat) {
        const QPointF hand(10, -27 + beat * 6);
        line(hand, hand + QPointF(-2, -4), 1.1, "#899899");
        oval({hand.x() - 4, hand.y() - 7, 4, 4}, "#d6a05f");
    }
    p.restore();
}

// Figures use foot coordinates so a single walk cycle works across room layouts.
// Draw a background character with the supplied appearance and stride.
void drawBystander(QPainter& p, QPointF feet, QColor shirt, QColor skin, double phase, bool left,
                   bool seated) {
    p.save();
    p.translate(feet);
    p.scale(0.82, 0.82);
    drawAvatar(p, {}, Appearance{skin, shirt}, seated ? Activity::Relax : Activity::Idle, phase / 4,
               phase, seated ? 0 : 0.67, {left ? -1. : 1., 0});
    p.restore();
}

// WindowEnding

namespace {
constexpr double pi = 3.141592653589793;
// Convert elapsed time to a clamped fraction of one animation phase.
double progress(double time, double start, double length) {
    return std::clamp((time - start) / length, 0., 1.);
}
// Draw centered ending text with the requested size and color.
void caption(QPainter& p, QRectF rect, int size, const QString& text, QColor color) {
    QFont font("Work Sans");
    font.setPixelSize(size);
    font.setBold(true);
    p.setFont(font);
    p.setPen(color);
    p.drawText(rect, Qt::AlignCenter, text);
}
}
// Format the elapsed simulation ticks as the ending score.
QString WindowEnding::scoreText(const WorldSnapshot& state) {
    return QStringLiteral("Score %1").arg(state.ticks);
}
// Explain whether exhaustion, a missed sitting or a failing grade ended the run.
QString WindowEnding::reason(const WorldSnapshot& s) {
    if (s.exhausted)
        return QStringLiteral("Still awake at 06:00");
    if (s.exam.result == ExamResult::Missed)
        return QStringLiteral("Missed the 18:00 exam deadline");
    return QStringLiteral("Exam failed   %1/5   (pass %2)").arg(s.exam.score).arg(Exam::target);
}
// Animate the student's exit and reveal the final result.
void WindowEnding::paint(QPainter& p, const WorldSnapshot& state, const Appearance& look, QPointF start,
                         double t) {
    p.save();
    const QPointF opening(231, 57);
    const double windup = progress(t, 0, .55);
    const double flight = progress(t, .55, .80);
    const double away = progress(t, 1.35, .53);
    // The rug winds up like an accordion, then sends the student out in a somersault.
    if (t < 1.35) {
        const double coil = std::sin(pi * windup) * 4 + std::sin(pi * flight) * (1 - flight) * 18;
        QPainterPath spring(start + QPointF(-12, 2));
        for (int i = 1; i <= 6; ++i)
            spring.lineTo(start + QPointF(i % 2 ? 11 : -11, 2 - (3 + coil) * i / 6));
        p.setPen(QPen(QColor("#976544"), 2.5, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawPath(spring);
    }
    // Interpolate the avatar's position, rotation and scale through the window.
    if (away < 1) {
        QPointF feet = start + (opening - start) * flight - QPointF(0, 32 * std::sin(pi * flight));
        feet += QPointF(17 * away, -18 * std::sin(pi * away) + 12 * away);
        const double scale = (1 - .45 * flight) * (1 - away);
        const double squash = .24 * std::sin(pi * windup);
        p.save();
        p.translate(feet);
        p.scale(scale * (1 + squash), scale * (1 - squash));
        p.rotate(-360 * flight - 150 * away);
        drawAvatar(p, {}, look, Activity::Idle, t, t * 18, flight, {1, 0});
        p.restore();
    }
    if (t >= 1.35) {
        // One shoe misses the window and bounces back onto the sill.
        const double drop = progress(t, 1.35, .96);
        const QPointF shoe(230 + 30 * drop, 56 + 25 * drop - 28 * std::sin(pi * drop) -
                                                6 * std::abs(std::sin(3 * pi * drop)));
        p.save();
        p.translate(shoe);
        p.rotate(300 * (1 - drop));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#9a694e"));
        p.drawRoundedRect(QRectF(-5, -4, 7, 5), 2, 2);
        p.setBrush(QColor("#ffe5aa"));
        p.drawRoundedRect(QRectF(-5, -1, 12, 3), 1.5, 1.5);
        p.restore();
    }
    // Fade the burst around the window as its rays expand.
    if (t >= 1.75 && t < 2.4) {
        const double pop = progress(t, 1.75, .65);
        p.save();
        p.setOpacity(1 - pop);
        p.setPen(QPen(QColor("#fff3b0"), 2));
        // Draw eight evenly spaced rays around the window.
        for (int i = 0; i < 8; ++i) {
            const QPointF ray(std::cos(i * pi / 4), std::sin(i * pi / 4));
            p.drawLine(QPointF(248, 58) + ray * (3 + pop * 8), QPointF(248, 58) + ray * (8 + pop * 14));
        }
        p.restore();
    }
    // Fade in the final score and the reason the run ended.
    if (t >= 2.1) {
        p.setOpacity(progress(t, 2.1, .38));
        p.setBrush(QColor("#21383e"));
        p.setPen(QPen(QColor("#e2ba75"), 1.5));
        p.drawRoundedRect(QRectF(104, 177, 272, 100), 9, 9);
        caption(p, {105, 182, 270, 24}, 18, "GAME OVER", QColor("#ffe2a6"));
        caption(p, {105, 208, 270, 18}, 14, scoreText(state), QColor("#ff8984"));
        caption(p, {105, 230, 270, 16}, 11, reason(state), Qt::white);
        const QString line = state.exhausted ? "The alarm clock won by knockout."
                             : state.exam.result == ExamResult::Missed
                                 ? "Present in spirit. Absent on paper."
                                 : "The only thing that passed was his shoe.";
        caption(p, {105, 252, 270, 15}, 9, line, QColor("#b7d4cc"));
    }
    p.restore();
}

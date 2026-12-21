#include "RoomScene.hpp"
#include <cmath>
#include <QPainterPath>
#include "play/Avatar.hpp"

// Home

namespace {
// Draw a chair relative to its seat and mirror it for the opposite orientation.
void chair(QPainter& p, QPointF seat, bool facesLeft = true) {
    p.save();
    p.translate(seat);
    if (!facesLeft)
        p.scale(-1, 1);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#705646"));
    for (int x : {-9, 6})
        p.drawRoundedRect(QRectF(x, 1, 3, 13), 1, 1);
    p.setBrush(QColor("#527b72"));
    p.drawRoundedRect(QRectF(6, -18, 5, 20), 2, 2);
    p.setBrush(QColor("#82a793"));
    p.drawRoundedRect(QRectF(-12, -4, 24, 8), 3, 3);
    p.restore();
}
// Paint the striped cover over the bed.
void bedCover(QPainter& p) {
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#5f9690"));
    p.drawRoundedRect(QRectF(77, 99, 62, 72), 5, 5);
    p.setBrush(QColor("#9ac3ae"));
    p.drawRoundedRect(QRectF(76, 99, 9, 72), 3, 3);
    p.setPen(QPen(QColor("#82aba0"), 1.2));
    for (int y = 107; y < 166; y += 10)
        p.drawLine(88, y, 134, y);
    p.restore();
}
// Draw apartment scenery using the current light, power and activity state.
void paintApartment(QPainter& p, const WorldSnapshot& state, double time) {
    const bool power = state.powerOn;
    const bool night = DayCycle::isNight(state.minuteOfDay);
    // Fill a rounded rectangle for furniture and architectural details.
    auto box = [&](QRectF r, QColor c, double radius = 3) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawRoundedRect(r, radius, radius);
    };
    // Fill an ellipse centered at the supplied point.
    auto oval = [&](QPointF pt, double w, double h, QColor c) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(pt, w, h);
    };
    // Draw a rounded line of the requested width and color.
    auto line = [&](QPointF a, QPointF b, double w, QColor c) {
        p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b);
    };
    const QRectF view = p.clipBoundingRect().united(sceneBounds);
    p.fillRect(view, QColor("#d9ac89"));
    QLinearGradient wall(0, 0, 0, 108);
    wall.setColorAt(0, QColor("#f3d8ae"));
    wall.setColorAt(1, QColor("#d6bda0"));
    p.fillRect(QRectF(view.left(), view.top(), view.width(), 109 - view.top()), wall);
    // Stagger the floorboard joints across the visible floor.
    for (int row = 0; 112 + row * 24 < view.bottom(); ++row) {
        double y = 112 + row * 24;
        line({view.left(), y}, {view.right(), y}, 0.8, "#c79a7c");
        for (int x = (row % 2 ? 18 : 72) + 109 * int(std::floor((view.left()-72)/109)); x < view.right(); x += 109)
            line({double(x), y}, {double(x), y + 24}, 0.8, "#c79a7c");
    }
    box({view.left(), 103, view.width(), 8}, "#a88267", 0);
    QPainterPath arch;
    arch.moveTo(146, 83);
    arch.lineTo(146, 42);
    arch.cubicTo(146, -3, 312, -3, 312, 42);
    arch.lineTo(312, 83);
    arch.closeSubpath();
    p.save();
    p.setClipPath(arch, Qt::IntersectClip);
    QLinearGradient sky(0, 4, 0, 86);
    sky.setColorAt(0, night ? QColor("#343f66") : QColor("#79bfc3"));
    sky.setColorAt(1, night ? QColor("#797896") : QColor("#ffe0a8"));
    p.fillRect(QRectF(140, 0, 180, 85), sky);
    oval({271, 33}, 12, 12, "#ffe0ab");
    // Build the distant skyline inside the arched window.
    for (int i = 0; i < 16; ++i) {
        int h = 12 + i * 13 % 19;
        double x = 140 + i * 12;
        box({x, 84. - h, 15., double(h)}, "#b08e83", 1);
        box({x + 2, 81. - h, 7, 4}, "#b08e83", 1);
    }
    oval({190, 62}, 14, 13, "#768789");
    box({174, 62, 32, 22}, "#768789", 0);
    for (double x : {162., 214.}) {
        box({x, 39, 4, 44}, "#637e81", 1);
        box({x - 2, 46, 8, 3}, "#637e81", 1);
        QPainterPath cap;
        cap.moveTo(x - 1, 39);
        cap.quadTo(x + 1, 33, x + 2, 26);
        cap.quadTo(x + 3, 33, x + 5, 39);
        cap.closeSubpath();
        p.fillPath(cap, QColor("#637e81"));
    }
    if (!state.gameOver())
        for (double x : {200., 254.})
            line({x, 8}, {x, 82}, 2.4, "#806952");
    p.restore();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#8c7058"), 3));
    p.drawPath(arch);
    box({141, 81, 176, 5}, "#aa8062", 2);
    const QColor spines[] = {"#688b89", "#bb6956", "#d8a448", "#495c67"};
    // Vary the heights and colors of the books on the shelf.
    for (int i = 0; i < 8; ++i) {
        double h = 10 + (i * 7) % 14;
        box({31. + i * 6, 61 - h, 5, h}, spines[i % 4], 1);
    }
    box({26, 61, 61, 4}, "#88664e", 2);
    box({360, 22, 37, 48}, "#88654f");
    box({363, 25, 31, 42}, "#fff0ce");
    oval({382, 40}, 7, 7, "#d99859");
    QPainterPath dune;
    dune.moveTo(365, 61);
    dune.quadTo(377, 33, 392, 59);
    dune.lineTo(392, 63);
    dune.lineTo(365, 63);
    p.fillPath(dune, QColor("#748b7b"));
    // Arrange stems and leaves above the pot.
    for (int i = 0; i < 5; ++i) {
        QPointF end(432 + std::sin(i * 1.3) * 10, 46 + (i % 3) * 5);
        line({432, 65}, end, 1, "#567e66");
        oval(end, 4, 7, "#669074");
    }
    box({424, 61, 16, 13}, "#bc7961");
    box({102, 198, 272, 64}, "#af6957", 9);
    box({106, 201, 264, 58}, "#edbf8d", 8);
    box({109, 204, 258, 52}, "#b97060", 7);
    // Repeat the diamond motif across the rug.
    for (int i = 0; i < 5; ++i) {
        p.save();
        p.translate(139 + i * 50, 230);
        p.scale(1., 0.68);
        p.rotate(45);
        box({-14, -14, 28, 28}, "#efcaa0", 2);
        box({-10, -10, 20, 20}, "#638681", 2);
        box({-5, -5, 10, 10}, "#e8b083", 1);
        p.restore();
    }
    box({27, 90, 116, 91}, "#815f50", 8);
    box({31, 99, 108, 72}, "#f5dfba", 8);
    box({37, 111, 33, 47}, "#e1caa7", 7);
    box({36, 108, 32, 46}, "#fff0d7", 7);
    bedCover(p);
    for (double x : {188., 237.})
        box({x, 124, 5, 23}, "#916d53", 2);
    box({183, 107, 62, 25}, "#b48260", 4);
    box({183, 104, 62, 21}, "#e4b989", 4);
    box({190, 83, 33, 26}, "#42565d", 3);
    box({193, 86, 27, 18}, power ? "#8bbdb3" : "#445457", 2);
    // Add the powered desk's study details.
    if (state.activity == Activity::Study && power) {
        line({197, 91}, {214, 91}, 1, "#e3f1cc");
        line({197, 96}, {209, 96}, 1, "#e3f1cc");
    }
    box({187, 109, 39, 4}, "#627775", 1);
    box({222, 116, 21, 8}, "#fff0d2", 2);
    line({232, 117}, {232, 122}, 0.8, "#c19d7c");
    line({232, 107}, {235, 93}, 2, "#6a7f74");
    oval({235, 91}, 7, 4, power ? "#ffe1a1" : "#ae926f");
    chair(p, {252, 135});
    box({347, 128, 101, 54}, "#a76659", 9);
    box({351, 123, 93, 31}, "#c7806e", 9);
    box({355, 149, 82, 23}, "#e5a18a", 8);
    line({396, 153}, {396, 169}, 1, "#c58370");
    for (double x : {345., 436.})
        box({x, 139, 13, 36}, "#cc8a76", 6);
    box({363, 134, 24, 17}, "#eccd99", 6);
    box({435, 140, 8, 12}, "#465963", 2);
    box({24, 239, 58, 19}, "#a9795d", 4);
    box({36, 219, 35, 22}, "#394d58", 4);
    box({39, 222, 29, 16}, state.activity == Activity::Gaming ? "#385865" : "#7cb5a9", 2);
    // Show the console's active display during gaming.
    if (state.activity == Activity::Gaming) {
        const double ballX = std::asin(std::sin(time * 2.3)) * 2 / 3.14159265;
        const double ballY = std::sin(time * 3);
        box({41, 227 + 3 * ballY, 2, 6}, "#f7e6b8", 0.5);
        box({64, 227 - 3 * ballY, 2, 6}, "#527676", 0.5);
        oval({53.5 + 10 * ballX, 230 + 4 * ballY}, 1.6, 1.6, "#fff0c7");
    } else
        oval({58, 227}, 3, 3, "#eac48a");
    box({29, 244, 22, 4}, "#e3d8bd", 2);
    chair(p, {392, 253}, false);
    box({403, 243, 53, 31}, "#956f54", 5);
    box({399, 235, 60, 23}, "#ddb487", 8);
    oval({411, 246}, 12, 6, "#f9e9c5");
    oval({411, 245}, 9, 4, "#a66750");
    oval({432, 245}, 9, 4, "#edcd90");
    box({66, 245, 20, 13}, "#526f70", 5);
    box({65, 241, 22, 9}, "#88a99b", 4);
}
}

// Supply the apartment's display name.
QString Home::name() const {
    return "Cairo apartment";
}
// Layer the bed cover over the avatar as it settles into sleep.
void Home::paintForeground(QPainter& p, Activity pose, double amount) const {
    if (pose == Activity::Sleep && amount > 0) {
        p.save();
        p.setOpacity(amount);
        bedCover(p);
        p.restore();
    }
}
// Paint the apartment using the shared room interface.
void Home::paint(QPainter& p, const WorldSnapshot& s, double time, double, QPointF) const {
    paintApartment(p, s, time);
}
// Define furniture obstacles, approach points and activities.
const std::vector<Station>& Home::stations() const {
    static const std::vector<Station> items{
        {Activity::Sleep, "Sleep", {26, 96, 117, 86}, {86, 188}, {66, 185, 40, 16}, {91, 138}, 1},
        {Activity::Study, "Study", {181, 90, 85, 66}, {250, 162}, {230, 159, 40, 18}, {252, 146}, -1},
        {Activity::Chat,
         "Call a friend",
         {346, 126, 103, 59},
         {397, 191},
         {377, 188, 40, 16},
         {400, 170},
         1},
        {Activity::Eat, "Eat", {382, 237, 77, 40}, {375, 264}, {355, 252, 24, 24}, {392, 264}, 1},
        {Activity::Gaming,
         "Play console",
         {23, 220, 65, 40},
         {94, 245},
         {91, 231, 18, 27},
         {76, 255},
         -1}};
    return items;
}
// Place the doors leading to campus and the courtyard.
const std::vector<Door>& Home::exits() const {
    static const std::vector<Door> doors{{Location::University, {475, 195, 25, 32}, {11, 211}},
                                         {Location::Courtyard, {204, 301, 72, 23}, {240, 126}}};
    return doors;
}

// University

namespace {
// Paint a labeled sign at the supplied classroom rectangle.
void sign(QPainter& p, QRect rect, QString text) {
    p.fillRect(rect, QColor("#24444c"));
    QFont font = p.font();
    font.setPixelSize(9);
    font.setBold(true);
    p.setFont(font);
    p.setPen(QColor("#ffe4ae"));
    p.drawText(rect, Qt::AlignCenter, text);
    p.setPen(Qt::NoPen);
}
}

// Supply the university's display name.
QString University::name() const {
    return "University | OOP lecture hall";
}
// Paint the classroom and its occupants for the current world state.
void University::paint(QPainter& p, const WorldSnapshot& state, double t, double, QPointF player) const {
    const auto view = p.clipBoundingRect().united(sceneBounds);
    p.fillRect(view, QColor("#b29d82"));
    p.fillRect(QRectF(view.left(), view.top(), view.width(), 105-view.top()), QColor("#c4b898"));
    p.setPen(QColor("#a29079"));
    for (int x = -12 + 32 * int(std::floor((view.left()+12)/32)); x < view.right(); x += 32)
        p.drawLine(x, 106, x, int(view.bottom()));
    for (int y = 106; y < view.bottom(); y += 24)
        p.drawLine(QPointF(view.left(), y), QPointF(view.right(), y));
    p.fillRect(107, 17, 262, 63, QColor("#896e51"));
    sign(p, {111, 21, 254, 55}, "Object-Oriented Programming");
    const double teacherX = 236 + 42 * std::sin(t * 0.38);
    drawBystander(p, {teacherX, 119}, "#374f66", "#a97655", t * 4, player.x() < teacherX);
    p.fillRect(QRectF(teacherX - 4, 101, 8, 7), QColor("#b68a57"));
    // Classmates occupy the outer desks, leaving both player stations accessible.
    for (int i = 0; i < 4; ++i) {
        const int x = 31 + i * 138;
        const QColor shirts[] = {"#718f7d", "#ae6861", "#6d859a", "#a58a65"};
        drawBystander(p, {double(x), 106.0}, shirts[i], i % 2 ? "#b98060" : "#d7a67d", t * 3 + i, false,
                      true);
        p.fillRect(x - 17, 99, 36, 6, QColor("#b88860"));
        p.fillRect(x - 14, 105, 3, 8, QColor("#795f4d"));
        p.fillRect(x + 6, 97, 9, 2, QColor("#f2e1bc"));
    }
    // Draw the furniture at the same station bounds used for interaction.
    for (const auto& item : stations()) {
        // Seat and writing surface meet at the right end of the desk.
        const int cx = int(item.poseFeet.x()), cy = int(item.poseFeet.y());
        p.fillRect(cx - 10, cy - 14, 20, 6, QColor("#345654"));
        p.fillRect(cx - 11, cy - 8, 22, 7, QColor("#648b78"));
        p.fillRect(cx - 9, cy - 1, 3, 5, QColor("#614e43"));
        p.fillRect(cx + 6, cy - 1, 3, 5, QColor("#614e43"));
        auto desk = item.obstacle.adjusted(0, 0, -20, -3);
        p.fillRect(desk, QColor("#805d4c"));
        p.fillRect(desk.adjusted(0, 0, 0, -9), QColor("#dfb482"));
        p.fillRect(QRectF(desk.right() - 20, desk.top() + 9, 19, 12), QColor("#f4e3bb"));
    }
}
// Define the classroom's study and exam stations.
const std::vector<Station>& University::stations() const {
    static const std::vector<Station> items{{Activity::SitExam,
                                             "Take exam seat",
                                             {292, 140, 108, 38},
                                             {386, 185},
                                             {366, 181, 40, 18},
                                             {386, 179},
                                             -1}};
    return items;
}
// Place the doorway back to the apartment.
const std::vector<Door>& University::exits() const {
    static const std::vector<Door> doors{{Location::Apartment, {-20, 195, 25, 32}, {465, 211}}};
    return doors;
}

// Courtyard

namespace {
// Animate the courtyard dog walker.
void dogWalker(QPainter& p, double t) {
    const double phase = t * 0.45;
    const double x = 177 + 105 * std::sin(phase);
    const int facing = std::cos(phase) >= 0 ? 1 : -1;
    drawBystander(p, {x, 219}, "#8f7395", "#be8864", t * 7, facing < 0);
    const auto dog = dogPosition(t);
    p.save();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#634a45"), 1));
    QPainterPath leash(QPointF(x + 7 * facing, 205));
    leash.quadTo((dog.x() + x) / 2, 220, dog.x() - 4 * facing, dog.y() - 3);
    p.drawPath(leash);
    p.translate(dog);
    p.scale(facing, 1);
    p.translate(-34, 5);
    p.setPen(Qt::NoPen);
    const double step = 2.5 * std::sin(t * 9);
    // Draw rounded strokes for the dog's moving legs and tail.
    auto leg = [&](QPointF a, QPointF b, double w, QColor c) {
        p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b);
    };
    leg({26, -6}, {25 + step, 0}, 2.7, "#ac784f");
    leg({37, -5}, {38 - step, 0}, 2.7, "#ac784f");
    leg({25, -7}, {20, -11 + std::sin(t * 8)}, 2.6, "#ce965a");
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ce965a"));
    p.drawEllipse(QRectF(23, -12, 19, 10));
    p.drawEllipse(QRectF(35, -17, 11, 11));
    p.setBrush(QColor("#f3cb8f"));
    p.drawEllipse(QRectF(41, -12, 8, 5));
    p.setBrush(QColor("#795744"));
    p.drawEllipse(QRectF(35, -17, 4, 8));
    p.setBrush(QColor("#383f41"));
    p.drawEllipse(QRectF(42, -14, 2, 2));
    p.drawEllipse(QRectF(46, -12, 3, 2));
    p.restore();
}
}

// Supply the courtyard's display name.
QString Courtyard::name() const {
    return "Yard";
}
// Define the outdoor area the avatar can walk through.
QRectF Courtyard::floorBounds() const {
    return sceneBounds.adjusted(9, 105, -9, -11);
}
// Paint the courtyard, its occupants and the football activity.
void Courtyard::paint(QPainter& p, const WorldSnapshot& state, double t, double dogTime,
                      QPointF player) const {
    const auto view = p.clipBoundingRect().united(sceneBounds);
    p.fillRect(view, QColor("#4c7866"));
    p.fillRect(QRectF(view.left(), view.top(), view.width(), 98-view.top()), QColor("#92ad8b"));
    p.fillRect(213, 95, 54, 219, QColor("#d2bb92"));
    p.fillRect(60, 182, 369, 39, QColor("#d2bb92"));
    p.setPen(Qt::NoPen);
    // Paint the line of fruit trees behind the courtyard.
    for (int x : {57, 155, 321, 413}) {
        p.fillRect(x - 4, 56, 9, 40, QColor("#795e4c"));
        p.setBrush(QColor("#426c57"));
        p.drawEllipse(x - 24, 20, 50, 51);
        p.setBrush(QColor("#658958"));
        p.drawEllipse(x - 22, 15, 37, 38);
        for (int i = 0; i < 3; i++) {
            p.setBrush(QColor("#eeb15c"));
            p.drawEllipse(x - 13 + i * 11, 41 - i % 2 * 8, 5, 5);
        }
    }
    for (int y = 143; y < 177; y += 9)
        p.fillRect(318, y, 77, 6, QColor("#926744"));
    p.fillRect(322, 175, 5, 7, QColor("#584d41"));
    p.fillRect(385, 175, 5, 7, QColor("#584d41"));
    dogWalker(p, dogTime);
    // A pair pass a ball across the lawn. The arc meets each foot on alternate beats.
    const double beat = (1 - std::cos(t * 1.65)) / 2;
    drawBystander(p, {56, 164}, "#aa6454", "#ce966f", t * 4);
    drawBystander(p, {144, 162}, "#d0ad66", "#ad7757", t * 4 + 2, true);
    p.setBrush(QColor("#eee0b2"));
    p.setPen(QColor("#725c4b"));
    QPointF ball(65 + 71 * beat, 158 - 70 * beat * (1 - beat));
    // Animate the ball while the student plays football.
    if (state.activity == Activity::Football) {
        const QPointF team[] = {{65, 158}, {136, 158}, player + QPointF(6, -2)};
        const double phase = std::fmod(t * 1.4, 3.0);
        const int from = int(phase);
        const double part = phase - from;
        ball = team[from] * (1 - part) + team[(from + 1) % 3] * part - QPointF(0, 50 * part * (1 - part));
    }
    p.drawEllipse(ball, 4, 4);
    drawBystander(p, {390, 181}, "#647e99", "#c38b66", t * 2, true, true);
}
// Define where the student can play, relax and interact outside.
const std::vector<Station>& Courtyard::stations() const {
    static const std::vector<Station> items{{Activity::Relax,
                                             "Rest on the bench",
                                             {316, 142, 82, 40},
                                             {357, 189},
                                             {337, 185, 40, 18},
                                             {351, 180},
                                             -1},
                                            {Activity::Football,
                                             "Join football",
                                             {69, 145, 59, 17},
                                             {98, 176},
                                             {79, 165, 38, 21},
                                             {98, 176},
                                             1}};
    return items;
}
// Place the exit leading back to the apartment.
const std::vector<Door>& Courtyard::exits() const {
    static const std::vector<Door> doors{{Location::Apartment, {204, 98, 72, 17}, {240, 293}}};
    return doors;
}

// Compute the dog's current position along its path.
QPointF dogPosition(double seconds) {
    const double phase = seconds * 0.45;
    return {177 + 105 * std::sin(phase) + 34 * std::tanh(5 * std::cos(phase)), 214};
}

// RoomScene

// The stone sill and jambs are also the clickable doorway.
QRectF Door::sill() const {
    QRectF box = threshold;
    if (box.width() < 35) {
        if (box.center().x() < sceneBounds.center().x())
            box.adjust(0, 0, 7, 0);
        else
            box.adjust(-7, 0, 0, 0);
    }
    return box;
}
// Determine which way to cross the door from its position in the room.
QPointF Door::outwardDirection() const {
    const auto p = threshold.center();
    if (threshold.width() < 35)
        return {p.x() < 240 ? -1. : 1., 0};
    return {0, p.y() < 150 ? -1. : 1.};
}

// Map a simulation location to its shared room scene.
const RoomScene& sceneFor(Location location) {
    static const Home home;
    static const University university;
    static const Courtyard courtyard;
    // Return the scene object corresponding to the requested world location.
    switch (location) {
    case Location::University:
        return university;
    case Location::Courtyard:
        return courtyard;
    default:
        return home;
    }
}

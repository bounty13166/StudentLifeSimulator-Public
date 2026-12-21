#include "Navigation.hpp"
#include <QLineF>
#include <limits>
#include <cmath>
#include "ApartmentCanvas.hpp"
#include "Avatar.hpp"
#include <algorithm>
#include <QMouseEvent>
#include <QKeyEvent>

// Navigation

namespace {
// Expand the obstacle bounds to leave clearance around furniture.
QRectF barrier(const Station& station) {
    return station.obstacle.adjusted(-2, -2, 2, 2);
}
}
// Check whether the straight path between two points clears the room's obstacles.
bool canWalkSegment(const RoomScene& scene, QPointF from, QPointF to) {
    if (!walkable(scene, from) || !walkable(scene, to))
        return false;
    const QLineF line(from, to);
    // Reject a straight segment that crosses a furniture barrier.
    for (const auto& station : scene.stations()) {
        const auto r = barrier(station);
        for (const auto& edge :
             {QLineF(r.topLeft(), r.topRight()), QLineF(r.topRight(), r.bottomRight()),
              QLineF(r.bottomRight(), r.bottomLeft()), QLineF(r.bottomLeft(), r.topLeft())})
            if (line.intersects(edge, nullptr) == QLineF::BoundedIntersection)
                return false;
    }
    return true;
}
// Check that a point is on the floor and outside furniture barriers.
bool walkable(const RoomScene& scene, QPointF point) {
    if (!scene.floorBounds().contains(point))
        return false;
    for (const auto& station : scene.stations())
        if (barrier(station).contains(point))
            return false;
    return true;
}
// Find a route using a direct segment or a shortest path around furniture.
std::deque<QPointF> walkingRoute(const RoomScene& scene, QPointF start, QPointF finish) {
    if (!walkable(scene, start) || !walkable(scene, finish))
        return {};
    if (canWalkSegment(scene, start, finish))
        return {finish};
    // The shortest walk can turn at a furniture corner. Connect corners with clear sight lines.
    std::vector<QPointF> nodes{start, finish};
    // Add walkable corners around each obstacle as candidate waypoints.
    for (const auto& station : scene.stations()) {
        const auto r = barrier(station).adjusted(-1, -1, 1, 1);
        for (auto corner : {r.topLeft(), r.topRight(), r.bottomLeft(), r.bottomRight()})
            if (walkable(scene, corner))
                nodes.push_back(corner);
    }
    const int count = static_cast<int>(nodes.size());
    std::vector<double> distance(count, std::numeric_limits<double>::infinity());
    std::vector<int> parent(count, -1);
    std::vector<bool> visited(count);
    // Dijkstra searches from the start (node 0) to the destination (node 1).
    distance[0] = 0;
    for (int step = 0; step < count; ++step) {
        int best = -1;
        // Choose the nearest unvisited waypoint.
        for (int i = 0; i < count; ++i)
            if (!visited[i] && (best < 0 || distance[i] < distance[best]))
                best = i;
        if (best < 0 || !std::isfinite(distance[best]) || best == 1)
            break;
        visited[best] = true;
        // Try a shorter path to each visible neighbor.
        for (int j = 0; j < count; ++j) {
            if (visited[j] || !canWalkSegment(scene, nodes[best], nodes[j]))
                continue;
            const double candidate = distance[best] + QLineF(nodes[best], nodes[j]).length();
            if (candidate < distance[j]) {
                distance[j] = candidate;
                parent[j] = best;
            }
        }
    }
    std::deque<QPointF> path;
    // Follow predecessor links backward to build the route in walking order.
    if (parent[1] >= 0)
        for (int i = 1; i != 0; i = parent[i])
            path.push_front(nodes[i]);
    return path;
}

// Movement

// Ease the transition into or out of a furniture pose.
double ApartmentCanvas::poseBlend() const {
    return poseProgress_ * poseProgress_ * (3. - 2. * poseProgress_);
}
// Blend the avatar's floor position toward the station's pose position.
QPointF ApartmentCanvas::avatarFeet() const {
    if (!occupied_)
        return feet_;
    const double blend = poseBlend();
    const double lift = occupied_->activity == Activity::Sleep ? 7. : 2.;
    return feet_ + (occupied_->poseFeet - feet_) * blend - QPointF(0, lift * 4 * blend * (1 - blend));
}
// Advance walking, furniture transitions and footsteps for one time slice.
void ApartmentCanvas::advanceMotion(double dt) {
    seconds_ += dt;
    const double settle = 1 - std::exp(-16 * dt);
    const bool dogWaiting = station_ && station_->activity == Activity::PetDog;
    if (!dogWaiting && !(occupied_ && occupied_->activity == Activity::PetDog))
        dogTime_ += dt;
    const auto& room = sceneFor(state_.location);
    auto held = [&](int a, int b) { return keys_.contains(a) || keys_.contains(b); };
    QPointF dir(int(held(Qt::Key_Right, Qt::Key_D)) - int(held(Qt::Key_Left, Qt::Key_A)),
                int(held(Qt::Key_Down, Qt::Key_S)) - int(held(Qt::Key_Up, Qt::Key_W)));
    const bool manual = !dir.isNull();
    // Let keyboard movement cancel a pending route or activity.
    if (manual) {
        clearRoute();
        wakeTime_ = 0;
        if (state_.activity != Activity::Idle)
            controller_->selectActivity(Activity::Idle);
    }
    // Finish the furniture transition before allowing the avatar to walk.
    if (occupied_) {
        wakeTime_ = std::max(0., wakeTime_ - dt);
        const bool usingFurniture = state_.activity != Activity::Idle || wakeTime_ > 0;
        const double duration = occupied_->activity == Activity::Sleep ? 0.55 : 0.32;
        poseProgress_ = std::clamp(poseProgress_ + (usingFurniture ? dt : -dt) / duration, 0., 1.);
        gait_ *= 1 - settle;
        if (usingFurniture || poseProgress_ > 0)
            return;
        occupied_.reset();
    }
    if (!manual && !route_.empty())
        dir = route_.front() - feet_;
    else if (!manual) {
        speed_ = 0;
        gait_ *= 1 - settle;
        return;
    }
    const double length = std::hypot(dir.x(), dir.y());
    const double desired =
        (!manual && route_.size() == 1) ? std::min(92., std::sqrt(2 * 360 * length)) : 92.;
    speed_ += std::clamp(desired - speed_, -360 * dt, 360 * dt);
    const double step = manual ? speed_ * dt : std::min(speed_ * dt, length);
    // Normalize the direction so diagonal movement keeps the same speed.
    if (length > 0.001) {
        dir /= length;
        QPointF next = feet_ + dir * step;
        // Clamp keyboard movement to the active room's floor.
        if (manual) {
            const auto floor = room.floorBounds();
            next.setX(std::clamp(next.x(), floor.left(), floor.right()));
            next.setY(std::clamp(next.y(), floor.top(), floor.bottom()));
        }
        // Cancel an obstructed route or slide manual movement along a clear axis.
        if (!canWalkSegment(room, feet_, next)) {
            // Stop automatic walking if its next step crosses an obstacle.
            if (!manual) {
                clearRoute();
                speed_ = 0;
                return;
            }
            const QPointF xOnly(next.x(), feet_.y()), yOnly(feet_.x(), next.y());
            if (xOnly != feet_ && canWalkSegment(room, feet_, xOnly))
                next = xOnly;
            else if (canWalkSegment(room, feet_, yOnly))
                next = yOnly;
            else
                next = feet_;
        }
        const QPointF moved = next - feet_;
        const double travel = std::hypot(moved.x(), moved.y());
        if (travel > 1e-6)
            facing_ = moved / travel;
        else if (manual)
            speed_ = 0;
        constexpr double stepSpacing = 40.0;
        const int lastStep = static_cast<int>(distance_ / stepSpacing);
        distance_ += travel;
        if (static_cast<int>(distance_ / stepSpacing) != lastStep) emit footstep();
        gait_ += (std::min(1., travel / (92. * dt)) - gait_) * settle;
        feet_ = next;
    }
    // Check whether the player is walking outward across an exit.
    if (manual) {
        for (const auto& exit : room.exits()) {
            const auto normal = exit.outwardDirection();
            if (exit.threshold.contains(feet_) && QPointF::dotProduct(dir, normal) > 0 &&
                QPointF::dotProduct(feet_ - exit.threshold.center(), normal) >= 0) {
                door_ = exit;
                keys_.clear();
                finishRoute();
                break;
            }
        }
    } else if (length - step < 0.02) {
        feet_ = route_.front();
        route_.pop_front();
        if (route_.empty())
            finishRoute();
    }
}
// Advance scene animation using the elapsed time since the previous frame.
void ApartmentCanvas::frame() {
    double dt = elapsed_.nsecsElapsed() / 1e9;
    elapsed_.restart();
    // Run the ending on its own animation clock.
    if (state_.gameOver()) {
        if (endingTime_ < WindowEnding::duration) {
            endingTime_ = std::min(WindowEnding::duration, endingTime_ + std::min(dt, .1));
            if (endingTime_ >= WindowEnding::duration)
                emit endingFinished();
            update();
        }
        return;
    }
    if (!playing_)
        return;
    // Let the avatar settle into its exam pose while movement is suspended.
    if (state_.activity == Activity::WriteExam) {
        if (occupied_) poseProgress_ = std::min(1., poseProgress_ + dt / 0.32);
        update();
        return;
    }
    // Discard OS suspension time. Integrate normal slow frames in small steps for collision accuracy.
    dt = std::min(dt, 0.25);
    // Split elapsed time into small movement steps while play is active.
    while (dt > 1e-6 && playing_) {
        double step = std::min(dt, 1. / 90);
        advanceMotion(step);
        dt -= step;
    }
    refreshBubble();
    update();
}

// Interaction

namespace {
// Label a door by the room it leads to.
QString doorVerb(Location location) {
    switch (location) {
    case Location::University:
        return "Enter campus";
    case Location::Courtyard:
        return "Enter yard";
    default:
        return "Go home";
    }
}
// Name the object used in the walking prompt.
QString targetName(Activity activity) {
    switch (activity) {
    case Activity::Study:
        return "desk";
    case Activity::Eat:
        return "table";
    case Activity::Chat:
        return "sofa";
    case Activity::Sleep:
        return "bed";
    case Activity::Gaming:
        return "console";
    case Activity::SitExam:
        return "exam seat";
    case Activity::Football:
        return "football game";
    case Activity::PetDog:
        return "dog";
    case Activity::Relax:
        return "bench";
    default:
        return {};
    }
}
// Recognize arrow keys and WASD as movement controls.
bool movementKey(int k) {
    return k == Qt::Key_Left || k == Qt::Key_Right || k == Qt::Key_Up || k == Qt::Key_Down ||
           k == Qt::Key_A || k == Qt::Key_D || k == Qt::Key_W || k == Qt::Key_S;
}
}

// Discard the pending arrival action along with the path.
void ApartmentCanvas::clearRoute() {
    route_.clear();
    station_.reset();
    door_.reset();
    destination_.clear();
}
// Anchor the interaction area to the moving dog.
Station ApartmentCanvas::dogStation() const {
    const auto dog = dogPosition(dogTime_);
    return {Activity::PetDog,
            "Pet the dog",
            {dog - QPointF(12, 11), QSizeF(24, 20)},
            dog + QPointF(-13, 9),
            {dog - QPointF(21, -4), QSizeF(28, 15)},
            dog + QPointF(-13, 9),
            1};
}
// Choose the nearest eligible target and check whether the student's feet are in reach.
std::optional<ApartmentCanvas::Interaction> ApartmentCanvas::nearbyInteraction() const {
    if (!playing_ || state_.gameOver() || occupied_ || state_.activity != Activity::Idle)
        return {};
    const auto& room = sceneFor(state_.location);
    std::optional<Interaction> best;
    double bestDistance = 32.;
    // Rank interaction targets by their distance from the avatar.
    auto consider = [&](QRectF floor, const QString& verb, auto item) {
        floor = floor.intersected(room.floorBounds());
        if (floor.isEmpty())
            return;
        const QPointF nearest(std::clamp(feet_.x(), floor.left(), floor.right()),
                              std::clamp(feet_.y(), floor.top(), floor.bottom()));
        const double distance = QLineF(feet_, nearest).length();
        // Stable station order breaks ties, including overlapping usable areas.
        if (distance < bestDistance) {
            bestDistance = distance;
            best = Interaction{floor, verb, item, floor.contains(feet_)};
        }
    };
    // Admit only stations the engine currently allows the student to use.
    auto considerStation = [&](const Station& s) {
        if (controller_->canSelectActivity(s.activity))
            consider(s.usableFloor, s.prompt, s);
    };
    for (const auto& s : room.stations())
        considerStation(s);
    if (state_.location == Location::Courtyard)
        considerStation(dogStation());
    for (const auto& door : room.exits())
        if (controller_->canEnter(door.destination))
            consider(door.threshold, doorVerb(door.destination), door);
    return best;
}
// Use a nearby station or approach a doorway when the player presses E.
void ApartmentCanvas::interact() {
    // Let the seated player open the console while gaming.
    if (playing_ && occupied_ && state_.activity == Activity::Gaming) {
        emit consoleRequested();
        return;
    }
    const auto hit = nearbyInteraction();
    if (!hit || !hit->inReach)
        return;
    keys_.clear();
    clearRoute();
    deniedUntil_ = 0;
    // Use a reachable station immediately or walk to the door's threshold.
    if (auto* station = std::get_if<Station>(&hit->target)) {
        useStation(*station);
    } else {
        door_ = std::get<Door>(hit->target);
        route_ = walkingRoute(sceneFor(state_.location), feet_, door_->threshold.center());
        if (route_.empty())
            clearRoute();
    }
    refreshBubble();
    update();
}
// Resolve a scene click to a reachable destination before replacing the current path.
void ApartmentCanvas::choose(QPointF point) {
    if (!playing_ || state_.gameOver())
        return;
    const auto& room = sceneFor(state_.location);
    std::optional<Station> station;
    std::optional<Door> door;
    for (const auto& item : room.stations()) {
        auto hitBox = item.obstacle;
        // Extend the click area above the desk, exam seat and bench.
        if (item.activity == Activity::Study || item.activity == Activity::SitExam ||
            item.activity == Activity::Relax)
            hitBox.adjust(0, -15, 0, 0);
        if (hitBox.contains(point)) {
            station = item;
            break;
        }
    }
    // Test the moving dog's current hitbox separately from fixed furniture.
    if (state_.location == Location::Courtyard) {
        const auto dog = dogStation();
        if (dog.obstacle.adjusted(-3, -4, 3, 5).contains(point))
            station = dog;
    }
    for (const auto& exit : room.exits())
        if (exit.sill().contains(point)) {
            door = exit;
            break;
        }
    // Recognize another click on the station already in use.
    if (station && occupied_ && occupied_->activity == station->activity &&
        (state_.activity != Activity::Idle || wakeTime_ > 0) && route_.empty()) {
        if (state_.activity == Activity::Gaming)
            emit consoleRequested();
        return;
    }
    // Explain why the selected station is unavailable.
    if (station && !controller_->canSelectActivity(station->activity)) {
        denied_ = station->activity == Activity::Study ? "Lights are off" : "Exam unavailable";
        deniedUntil_ = seconds_ + 2;
        refreshBubble();
        return;
    }
    // Show the travel restriction before starting a route to the door.
    if (door && !controller_->canEnter(door->destination)) {
        denied_ = "Campus is closed";
        deniedUntil_ = seconds_ + 2;
        refreshBubble();
        return;
    }
    QPointF target = point;
    QString walkingPrompt = "Walking";
    // Use the station's approach point so the avatar stops outside the furniture.
    if (station) {
        target = station->approach;
        walkingPrompt = "Walking to " + targetName(station->activity);
    } else if (door) {
        target = door->threshold.center();
        switch (door->destination) {
        case Location::University:
            walkingPrompt = "Walking to campus";
            break;
        case Location::Courtyard:
            walkingPrompt = "Walking to the yard";
            break;
        default:
            walkingPrompt = "Walking home";
        }
    }
    auto path = walkingRoute(room, feet_, target);
    if (path.empty())
        return;
    if (state_.activity != Activity::Idle && !controller_->selectActivity(Activity::Idle))
        return;
    clearRoute();
    wakeTime_ = 0;
    deniedUntil_ = 0;
    station_ = station;
    door_ = door;
    route_ = std::move(path);
    destination_ = walkingPrompt;
    refreshBubble();
}
// Apply the pending room change or station interaction on arrival.
void ApartmentCanvas::finishRoute() {
    const auto station = station_;
    const auto door = door_;
    clearRoute();
    speed_ = 0;
    // Request travel after reaching the doorway.
    if (door) {
        if (controller_->enter(door->destination)) {
            // The observer placed the player on the matching sill. Walk the remaining
            // distance into this room rather than snapping past the doorway.
            route_ = walkingRoute(sceneFor(state_.location), feet_, door->arrival);
        } else {
            denied_ = "Campus is closed";
            deniedUntil_ = seconds_ + 2;
        }
    } else if (station) {
        useStation(*station);
    }
    refreshBubble();
}
// Ask the engine to begin the activity before opening its screen.
void ApartmentCanvas::useStation(const Station& station) {
    speed_ = 0;
    occupied_ = station; // A night in bed can advance the clock during selectActivity.
    // Occupy the station once the engine accepts its activity.
    if (controller_->selectActivity(station.activity)) {
        facing_ = {station.facingX, 0};
        if (station.activity == Activity::Gaming)
            emit consoleRequested();
    } else {
        occupied_.reset();
        denied_ = station.activity == Activity::SitExam ? "Exam unavailable" : "Unavailable now";
        deniedUntil_ = seconds_ + 2;
    }
}

// Convert widget coordinates to scene coordinates for hit testing.
void ApartmentCanvas::mousePressEvent(QMouseEvent* e) {
    if (state_.activity == Activity::WriteExam) return;
    // Convert a left click to scene coordinates before choosing a target.
    if (e->button() == Qt::LeftButton) {
        setFocus();
        auto point = sceneTransform().inverted().map(e->position());
        if (sceneBounds.contains(point))
            choose(point);
    }
}
// Track movement continuously and trigger E once per press.
void ApartmentCanvas::keyPressEvent(QKeyEvent* e) {
    if (state_.activity == Activity::WriteExam) return;
    // Record held movement keys while play is active.
    if (playing_ && movementKey(e->key())) {
        keys_.insert(e->key());
        return;
    }
    // Handle the interaction key once per press.
    if (e->key() == Qt::Key_E && !e->isAutoRepeat()) {
        interact();
        return;
    }
    QWidget::keyPressEvent(e);
}
// Ignore synthetic releases caused by keyboard repeat.
void ApartmentCanvas::keyReleaseEvent(QKeyEvent* e) {
    if (!e->isAutoRepeat())
        keys_.remove(e->key());
}
// Stop held movement when another widget receives focus.
void ApartmentCanvas::focusOutEvent(QFocusEvent* e) {
    keys_.clear();
    QWidget::focusOutEvent(e);
}

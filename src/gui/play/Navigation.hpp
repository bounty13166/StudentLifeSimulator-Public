#pragma once
#include "rooms/RoomScene.hpp"
#include <deque>

// Test individual points and straight segments against the room geometry.
bool walkable(const RoomScene& scene, QPointF point);
bool canWalkSegment(const RoomScene& scene, QPointF from, QPointF to);
// Return the waypoints needed to walk from start to finish.
std::deque<QPointF> walkingRoute(const RoomScene& scene, QPointF start, QPointF finish);

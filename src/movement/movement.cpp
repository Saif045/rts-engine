#include "movement.hpp"
#include "../profiling.hpp"
#include <cassert>
#include <cmath>

void move(std::pmr::vector<Unit> &units, float deltaTime) {
  RTS_PROFILE_ZONE("Movement");
  for (auto &unit : units) {
    assert(unit.position.surfaceId == unit.destination.surfaceId);

    float dx = unit.destination.coordinates.x - unit.position.coordinates.x;
    float dy = unit.destination.coordinates.y - unit.position.coordinates.y;
    if (dx == 0.0f && dy == 0.0f) {
      continue;
    }
    float distanceSquared = dx * dx + dy * dy;
    float step = unit.movementSpeed * deltaTime;

    if (distanceSquared <= step * step) {
      unit.position.coordinates = unit.destination.coordinates;
      continue;
    }

    float factor = step / std::sqrt(distanceSquared);

    unit.position.coordinates.x += dx * factor;
    unit.position.coordinates.y += dy * factor;
  }
}
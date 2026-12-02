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

    float distance = std::sqrt(dx * dx + dy * dy);
    float step = unit.movementSpeed * deltaTime;

    if (distance <= step) {
      unit.position.coordinates = unit.destination.coordinates;
      continue;
    }

    unit.position.coordinates.x += (dx / distance) * step;
    unit.position.coordinates.y += (dy / distance) * step;
  }
}
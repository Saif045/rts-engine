#pragma once

#include <cstdint>
// #include <memory_resource>
#include <vector>

struct Vec2 {
  float x;
  float y;
};
struct Position {
  Vec2 coordinates;
  uint32_t surfaceId;
};
struct Unit {
  Position position;
  Position destination;
  float movementSpeed;
};

void move(std::pmr::vector<Unit> &units, float deltaTime);
#include "movement/movement.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

void expectNear(float actual, float expected, const char *message) {
  constexpr float tolerance = 0.0001f;

  if (!(std::abs(actual - expected) <= tolerance)) {
    std::cerr << "FAILED: " << message << " | Expected: " << expected
              << " | Actual: " << actual << '\n';

    std::exit(EXIT_FAILURE);
  }
}

void testMovement(const char *name, Vec2 start, Vec2 destination, float speed,
                  float dt, Vec2 expected) {
  std::pmr::vector<Unit> units;

  units.emplace_back(Position{start, 0}, Position{destination, 0}, speed);

  move(units, dt);

  expectNear(units[0].position.coordinates.x, expected.x, name);

  expectNear(units[0].position.coordinates.y, expected.y, name);

  std::cout << "PASSED: " << name << '\n';
}

int main() {
  testMovement("Positive movement", {0, 0}, {10, 0}, 2, 1, {2, 0});

  testMovement("Negative movement", {10, 0}, {0, 0}, 2, 1, {8, 0});

  testMovement("Diagonal movement", {0, 0}, {3, 4}, 2, 0.5f, {0.6f, 0.8f});

  testMovement("Prevent overshooting", {0, 0}, {3, 4}, 10, 1, {3, 4});

  testMovement("Exact arrival", {0, 0}, {3, 4}, 5, 1, {3, 4});

  testMovement("Stationary unit", {5, 5}, {5, 5}, 2, 1, {5, 5});

  testMovement("Zero movement speed", {0, 0}, {10, 0}, 0, 1, {0, 0});

  std::pmr::vector<Unit> empty;
  move(empty, 0.05f);

  return EXIT_SUCCESS;
}
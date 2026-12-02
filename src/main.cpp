
#include "./movement/movement.hpp"
#include "./profiling.hpp"
#include "./tracking_memory.hpp"
#include "helpers/helpers.hpp"

#include <cassert>
#include <iostream>
// #include <memory_resource>
// #include <thread>
#include <vector>

constexpr float tickRate = 20.0f;
constexpr float deltaTime = 1.0f / tickRate;
constexpr int maxUnits = 100000;
const int startingUnits = 100000;

void init(std::pmr::vector<Unit> &units) {
  RTS_PROFILE_ZONE("Initialization");

  units.reserve(maxUnits);

  for (int i = 0; i < startingUnits; ++i) {
    Position position{
        .coordinates = {.x = randomFloat(0, 100), .y = randomFloat(0, 100)},
        .surfaceId = 0};

    Position destination{
        .coordinates = {.x = randomFloat(0, 100), .y = randomFloat(0, 100)},
        .surfaceId = 0};

    float speed = randomFloat(1, 5);

    units.emplace_back(position, destination, speed);
  }
}

void run(std::pmr::vector<Unit> &units) {
  for (int tick = 0; tick < 10000; ++tick) {
    move(units, deltaTime);
  }

  double checksum = 0;

  for (const auto &unit : units) {
    checksum += unit.position.coordinates.x;
    checksum += unit.position.coordinates.y;
  }

  std::cout << checksum << '\n';
}

// void run(std::pmr::vector<Unit> &units) {
//   using Clock = std::chrono::steady_clock;

//   constexpr std::chrono::milliseconds tickDuration(50);

//   Clock::time_point nextTick = Clock::now();

//   while (true) {
//     {
//       RTS_PROFILE_ZONE("Simulation Tick");
//       move(units);
//     }

//     RTS_PROFILE_FRAME();
// #ifdef RTS_ENABLE_TRACY
//     TracyPlot("Unit Count", static_cast<int64_t>(units.size()));
//     TracyPlot("Unit Capacity", static_cast<int64_t>(units.capacity()));
// #endif

//     nextTick += tickDuration;
//     std::this_thread::sleep_until(nextTick);
//   }
// }

int main() {

  TrackingMemory memory;
  std::pmr::vector<Unit> units{&memory};
  init(units);
  run(units);

  return 0;
}

#include "simulation.hpp"
#include "profiling.hpp"

#include <chrono>
#include <thread>

void run(std::pmr::vector<Unit> &units, int ticks, int tickRate, RunMode mode) {
  using Clock = std::chrono::steady_clock;

  const float deltaTime = 1.0f / tickRate;

  const auto tickDuration = std::chrono::duration_cast<Clock::duration>(
      std::chrono::duration<double>{1.0 / tickRate});

  auto nextTick = Clock::now();

  for (int tick = 0; tick < ticks; ++tick) {
    {
      RTS_PROFILE_ZONE("Simulation Tick");

      move(units, deltaTime);

      // Future simulation systems go here.
    }

    RTS_PROFILE_FRAME();

#ifdef RTS_ENABLE_TRACY
    TracyPlot("Unit Count", static_cast<int64_t>(units.size()));

    TracyPlot("Unit Capacity", static_cast<int64_t>(units.capacity()));
#endif

    if (mode == RunMode::RealTime) {
      nextTick += tickDuration;
      std::this_thread::sleep_until(nextTick);
    }
  }
}
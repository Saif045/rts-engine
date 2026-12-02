#include "workload.hpp"
#include "helpers/helpers.hpp"
#include "profiling.hpp"

#include <algorithm>
#include <stdexcept>

void initWorkload(std::pmr::vector<Unit> &units, const WorkloadConfig &config) {
  RTS_PROFILE_ZONE("Initialization");

  if (config.unitCount < 0 || config.movingPercentage < 0 ||
      config.movingPercentage > 100) {
    throw std::invalid_argument("Invalid workload configuration");
  }

  units.clear();
  units.reserve(config.unitCount);

  std::mt19937 rng(config.seed);

  const auto movingCount =
      static_cast<int64_t>(config.unitCount) * config.movingPercentage / 100;

  for (int i = 0; i < config.unitCount; ++i) {
    Position position{{randomFloat(rng, 0, 100), randomFloat(rng, 0, 100)}, 0};

    Position destination{
        {randomFloat(rng, 1000, 1100), randomFloat(rng, 1000, 1100)}, 0};

    float speed = randomFloat(rng, 1, 5);

    if (i >= movingCount) {
      destination = position;
    }

    units.emplace_back(position, destination, speed);
  }

  std::shuffle(units.begin(), units.end(), rng);
}
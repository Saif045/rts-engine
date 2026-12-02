#pragma once

#include "movement/movement.hpp"

struct WorkloadConfig {
  int unitCount;
  int movingPercentage;
  uint32_t seed;
};

void initWorkload(std::pmr::vector<Unit> &units, const WorkloadConfig &config);
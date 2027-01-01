#pragma once

#include "config/config.hpp"
#include <benchmark/benchmark.h>
#include <optional>

namespace bench {
std::optional<EngineConfig> loadWorkload(benchmark::State &state, int units,
                                         int movingPct);
void reportThroughput(benchmark::State &state, const EngineConfig &config);
} // namespace bench

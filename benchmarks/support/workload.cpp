#include "support/workload.hpp"

namespace bench {
std::optional<EngineConfig> loadWorkload(benchmark::State &state, int units,
                                         int movingPct) {
  EngineConfig config;

  CLI::App app;
  configureOptions(app, config);

  std::vector<std::string> args;

  try {
    app.parse(args);
  } catch (const CLI::ParseError &error) {
    state.SkipWithError(error.what());
    return std::nullopt;
  }

  // Apply benchmark scenario overrides
  config.workload.unitCount = units;

  config.workload.movingPercentage = movingPct;

  config.mode = "fast";

  // Save effective configuration
  captureConfig(config, "units-" + std::to_string(config.workload.unitCount) +
                            "-moving-" +
                            std::to_string(config.workload.movingPercentage) +
                            ".toml");

  return config;
}

void reportThroughput(benchmark::State &state, const EngineConfig &config) {
  state.SetItemsProcessed(state.iterations() * config.ticks *
                          config.workload.unitCount);

  state.counters["ticks_per_iteration"] = config.ticks;
}

} // namespace bench

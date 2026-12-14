#include <benchmark/benchmark.h>

#include "config/config.hpp"
#include "simulation/simulation.hpp"
#include "workloads/workload.hpp"

#include <string>
#include <vector>

static void BM_Movement(benchmark::State &state) {
  EngineConfig config;

  CLI::App app;
  configureOptions(app, config);

  std::vector<std::string> args;

  try {
    app.parse(args);
  } catch (const CLI::ParseError &error) {
    state.SkipWithError(error.what());
    return;
  }

  // Apply benchmark scenario overrides
  config.workload.unitCount = static_cast<int>(state.range(0));

  config.workload.movingPercentage = static_cast<int>(state.range(1));

  config.mode = "fast";

  // Save effective configuration
  captureConfig(config, "units-" + std::to_string(config.workload.unitCount) +
                            "-moving-" +
                            std::to_string(config.workload.movingPercentage) +
                            ".toml");

  // Generate the initial world
  std::pmr::vector<Unit> initial;
  initWorkload(initial, config.workload);

  // Create mutable simulation state
  std::pmr::vector<Unit> units = initial;

  // Benchmark execution
  for (auto _ : state) {
    state.PauseTiming();

    units = initial;

    auto data = units.data();
    benchmark::DoNotOptimize(data);

    state.ResumeTiming();

    run(units, config.ticks, config.tickRate, RunMode::Unpaced);

    benchmark::ClobberMemory();
  }

  // Report workload throughput
  state.SetItemsProcessed(state.iterations() * config.ticks *
                          config.workload.unitCount);

  state.counters["ticks_per_iteration"] = config.ticks;
}

BENCHMARK(BM_Movement)
    ->ArgsProduct({{1000, 10000, 100000, 1000000}, {0, 50, 100}})
    ->ArgNames({"units", "moving_pct"})
    ->Unit(benchmark::kMillisecond);
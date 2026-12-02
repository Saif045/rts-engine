#include <benchmark/benchmark.h>

#include "config/config.hpp"
#include "simulation/simulation.hpp"
#include "workloads/workload.hpp"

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

  config.workload.unitCount = static_cast<int>(state.range(0));
  config.workload.movingPercentage = static_cast<int>(state.range(1));

  std::pmr::vector<Unit> initial;

  config.mode = "fast";

  captureConfig(config, "units-" + std::to_string(config.workload.unitCount) +
                            "-moving-" +
                            std::to_string(config.workload.movingPercentage) +
                            ".toml");

  initWorkload(initial, config.workload);

  std::pmr::vector<Unit> units = initial;

  constexpr int ticks = 100;

  for (auto _ : state) {
    state.PauseTiming();
    units = initial;
    state.ResumeTiming();

    benchmark::DoNotOptimize(units.data());

    run(units, config.ticks, config.tickRate, RunMode::Unpaced);

    benchmark::ClobberMemory();
  }

  state.SetItemsProcessed(state.iterations() * config.ticks *
                          config.workload.unitCount);
}

BENCHMARK(BM_Movement)
    ->ArgsProduct({{1000, 10000, 100000, 1000000}, {0, 50, 100}})
    ->ArgNames({"units", "moving_pct"})
    ->Unit(benchmark::kMillisecond);
#include "simulation/simulation.hpp"
#include "support/workload.hpp"

static void BM_Movement(benchmark::State &state) {
  const auto config =
      bench::loadWorkload(state, state.range(0), state.range(1));
  if (!config)
    return;

  // Generate the initial world
  std::pmr::vector<Unit> initial;
  initWorkload(initial, config->workload);

  // Create mutable simulation state
  std::pmr::vector<Unit> units = initial;

  // Benchmark execution
  for (auto _ : state) {
    state.PauseTiming();

    units = initial;

    auto data = units.data();
    benchmark::DoNotOptimize(data);

    state.ResumeTiming();

    run(units, config->ticks, config->tickRate, RunMode::Unpaced);

    benchmark::ClobberMemory();
  }

  bench::reportThroughput(state, *config);
}

BENCHMARK(BM_Movement)
    ->ArgsProduct({{1000, 10000, 100000, 1000000}, {0, 50, 100}})
    ->ArgNames({"units", "moving_pct"})
    ->Unit(benchmark::kMillisecond);

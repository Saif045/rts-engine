
#include "movement/movement.hpp"
#include <benchmark/benchmark.h>
#include <random>

static void BM_Movement(benchmark::State &state) {
  std::pmr::vector<Unit> initial;
  initial.reserve(state.range(0));

  std::mt19937 rng(42);
  std::uniform_real_distribution<float> coord(0, 100);
  std::uniform_real_distribution<float> speed(1, 5);

  for (int64_t i = 0; i < state.range(0); ++i) {
    Position position{{coord(rng), coord(rng)}, 0};

    Position destination{{coord(rng) + 1000, coord(rng) + 1000}, 0};

    initial.emplace_back(position, destination, speed(rng));
  }

  std::pmr::vector<Unit> units = initial;

  constexpr int ticks = 100;

  for (auto _ : state) {
    state.PauseTiming();

    units = initial;

    state.ResumeTiming();

    benchmark::DoNotOptimize(units.data());

    for (int tick = 0; tick < ticks; ++tick) {
      move(units, 0.05f);
    }

    benchmark::ClobberMemory();
  }

  state.SetItemsProcessed(state.iterations() * ticks * state.range(0));
}

BENCHMARK(BM_Movement)
    ->Arg(1000)
    ->Arg(10000)
    ->Arg(100000)
    ->Arg(1000000)
    ->Unit(benchmark::kMillisecond);

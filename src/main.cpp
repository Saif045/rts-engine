#include "config/config.hpp"
#include "simulation/simulation.hpp"
#include "tracking_memory.hpp"
#include "workloads/workload.hpp"

// #include <iostream>
// #include <string_view>
#include <string>

int main(int argc, char *argv[]) {

  EngineConfig config;

  CLI::App app{"RTS Engine"};

  configureOptions(app, config);

  CLI11_PARSE(app, argc, argv);

  captureConfig(config, "effective.toml");

  RunMode mode = config.mode == "fast" ? RunMode::Unpaced : RunMode::RealTime;

  //
  TrackingMemory memory;
  std::pmr::vector<Unit> units{&memory};

  initWorkload(units, config.workload);

  run(units, config.ticks, config.tickRate, mode);

  // double checksum = 0;

  // for (const auto &unit : units) {
  //   checksum += unit.position.coordinates.x;
  //   checksum += unit.position.coordinates.y;
  // }

  // std::cout << checksum << '\n';

  return 0;
}
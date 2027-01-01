#include "config/config.hpp"
#include "simulation/simulation.hpp"
#include "tracking_memory.hpp"
#include "workloads/workload.hpp"

#include <memory_resource>
#include <string>

int main(int argc, char *argv[]) {

  EngineConfig config;

  CLI::App app{"RTS Engine"};

  configureOptions(app, config);

  CLI11_PARSE(app, argc, argv);

  captureConfig(config, "effective.toml");

  RunMode mode = config.mode == "fast" ? RunMode::Unpaced : RunMode::RealTime;

  auto *resource = std::pmr::get_default_resource();
#ifdef RTS_ENABLE_TRACY
  TrackingMemory tracking(resource);
  resource = &tracking;
#endif
  std::pmr::vector<Unit> units{resource};

  initWorkload(units, config.workload);

  run(units, config.ticks, config.tickRate, mode);

  return 0;
}

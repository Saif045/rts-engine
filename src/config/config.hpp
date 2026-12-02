#pragma once

#include "workloads/workload.hpp"
#include <CLI/CLI.hpp>
#include <string>

struct EngineConfig {
  WorkloadConfig workload{};
  int tickRate{};
  int ticks{};
  std::string mode;
};
void captureConfig(const EngineConfig &config, const std::string &filename);
void configureOptions(CLI::App &app, EngineConfig &config);
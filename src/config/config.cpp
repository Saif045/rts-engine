#include "config.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>

void configureOptions(CLI::App &app, EngineConfig &config) {
  const char *path = std::getenv("RTS_CONFIG");

  app.set_config("--config", path ? path : "rts.toml", "Configuration file",
                 true);

  app.add_option("--units", config.workload.unitCount)
      ->check(CLI::NonNegativeNumber)
      ->required();

  app.add_option("--moving_pct", config.workload.movingPercentage)
      ->check(CLI::Range(0, 100))
      ->required();

  app.add_option("--seed", config.workload.seed)->required();

  app.add_option("--tick_rate", config.tickRate)
      ->check(CLI::PositiveNumber)
      ->required();

  app.add_option("--ticks", config.ticks)
      ->check(CLI::PositiveNumber)
      ->required();

  app.add_option("--mode", config.mode)
      ->check(CLI::IsMember({"realtime", "fast"}))
      ->required();
}

void captureConfig(const EngineConfig &config, const std::string &filename) {
  const char *directory = std::getenv("RTS_CAPTURE_DIR");

  if (!directory) {
    return;
  }

  std::filesystem::path path(directory);
  std::filesystem::create_directories(path);

  std::ofstream file(path / filename);
  file.exceptions(std::ios::failbit | std::ios::badbit);

  file << "units = " << config.workload.unitCount << '\n'
       << "moving_pct = " << config.workload.movingPercentage << '\n'
       << "seed = " << config.workload.seed << '\n'
       << "tick_rate = " << config.tickRate << '\n'
       << "ticks = " << config.ticks << '\n'
       << "mode = \"" << config.mode << "\"\n";

  file.close();
}
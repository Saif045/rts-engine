#pragma once

#include "movement/movement.hpp"

enum class RunMode { RealTime, Unpaced };

void run(std::pmr::vector<Unit> &units, int ticks, int tickRate, RunMode mode);
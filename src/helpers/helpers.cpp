#include "helpers.hpp"

float randomFloat(std::mt19937 &rng, float min, float max) {
  std::uniform_real_distribution<float> distribution(min, max);

  return distribution(rng);
}
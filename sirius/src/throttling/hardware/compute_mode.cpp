#include "compute_mode.hpp"

// TODO At the time of writing this, these values are based on a V100. A general purpose approach is needed.
std::array<unsigned int, 5> const ComputeMode::default_frequencies = {
  210,
  1500,
  2205,
  3105,
  3105,
};

std::array<std::string, 5> const ComputeMode::names = {
  "PCIE_BOUND",
  "MEMORY_BOUND",
  "BALANCED",
  "COMPUTE_BOUND",
  "UNKNOWN",
};

unsigned int ComputeMode::mode_to_frequency(Mode m) {
  return default_frequencies[m];
}

std::string ComputeMode::mode_to_name(Mode m) {
  return names[m];
}

ComputeMode::ComputeMode(Mode m): value(m), frequency(mode_to_frequency(m)) {}

ComputeMode::ComputeMode(unsigned int freq): value(Mode::UNKNOWN), frequency(freq) {}

ComputeMode::Mode ComputeMode::get_mode() {
  return value;
}

unsigned int ComputeMode::get_frequency() {
    return frequency;
}

std::string ComputeMode::get_name() {
  return mode_to_name(value);
}

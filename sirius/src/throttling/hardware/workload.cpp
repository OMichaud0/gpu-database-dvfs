// Standard library
#include <algorithm>
#include <iostream>

// Project include
#include "workload.hpp"

/*
################################################################################
################################################################################
Content workloads
*/

ConstantFrequencyWorkload::ConstantFrequencyWorkload(): frequency(0) {}

ConstantFrequencyWorkload::ConstantFrequencyWorkload(unsigned int frequency): frequency(frequency) {}

void ConstantFrequencyWorkload::start() {}

void ConstantFrequencyWorkload::stop() {}

bool ConstantFrequencyWorkload::is_ready() {
  return true;
}

unsigned int ConstantFrequencyWorkload::get_frequency() {
  return frequency;
}

MinFrequencyWorkload::MinFrequencyWorkload() {
  frequency = gpu.get_min_supported_graphics_clock();
}

MaxFrequencyWorkload::MaxFrequencyWorkload() {
  frequency = gpu.get_max_supported_graphics_clock();
}

/*
################################################################################
################################################################################
LearnedWorkload
*/

LearnedWorkload::LearnedWorkload(
  std::string name,
  int num_warmup_steps /*= 5*/,
  int num_measurement_steps /*= 5*/,
  int num_communication_warmup_steps /*= 5*/,
  double timing_threshold /*= 0.05*/,
  double min_length_ms /*= 25.0*/,
  bool stabilized_last_mile_search /*= false*/):
  name(name),
  num_warmup_steps(num_warmup_steps),
  num_measurement_steps(num_measurement_steps),
  num_communication_warmup_steps(num_communication_warmup_steps),
  timing_threshold(timing_threshold),
  min_length_ms(min_length_ms),
  stabilized_last_mile_search(stabilized_last_mile_search),
  measurement() {
  // TODO Currently initialized with current CUDA device, support more config options
  gpu = GPU();
  supported_frequencies = gpu.get_currently_supported_graphics_clock();
  mode = LearnedWorkloadModes::WARMUP;
  search = new PseudoBinarySearch(0, supported_frequencies.size());
}

LearnedWorkload::~LearnedWorkload() {
  delete search;
}

void LearnedWorkload::update_warmup() {
  if (measurement.get_num_measurements() >= num_warmup_steps) {
    mode = LearnedWorkloadModes::INITIAL_MEASUREMENT;
    measurement.reset();
  }
}

void LearnedWorkload::update_initial_measurement() {
  if (measurement.get_num_measurements() >= num_measurement_steps) {
    mode = LearnedWorkloadModes::COMMUNICATION_WARMUP;
    reference_timing = measurement.get();
    measurement.reset();
  }
}

void LearnedWorkload::update_communication_warmup() {
  if (measurement.get_num_measurements() >= num_communication_warmup_steps) {
    mode = LearnedWorkloadModes::SEARCH;
    search_update_frequency();
    measurement.reset();
  }
}

void LearnedWorkload::update_search() {
  if (search->is_done()) {
    mode = LearnedWorkloadModes::TWEAKING;
    int cur_index = search->get_index();
    delete search;
    if (stabilized_last_mile_search) {
      search = new StabilizedPointUpdateSearch(0, supported_frequencies.size(), cur_index);
    } else {
      search = new PointUpdateSearch(0, supported_frequencies.size(), cur_index);
    }
  } else {
    search_update();
  }
}

void LearnedWorkload::update_tweaking() {
  if (measurement.get_num_measurements() >= num_measurement_steps) {
    search_update();
  }
}

bool LearnedWorkload::within_threshold(double cur_timing) {
  double diff = std::abs(cur_timing - reference_timing);
  return (diff / reference_timing) < timing_threshold;
}

void LearnedWorkload::search_update_frequency() {
  current_frequency = supported_frequencies[search->get_index()];
}

void LearnedWorkload::search_update() {
  double cur_timing = measurement.get();
  bool go_left = true;
  if (cur_timing < reference_timing || within_threshold(cur_timing)) {
    search->move_left();
  } else {
    search->move_right();
    go_left = false;
  }
  search_update_frequency();
  measurement.reset();
}

bool LearnedWorkload::long_enough() {
  return measurement.get() >= min_length_ms;
}

void LearnedWorkload::start() {
  switch(mode) {
    case LearnedWorkloadModes::WARMUP: update_warmup(); break;
    case LearnedWorkloadModes::INITIAL_MEASUREMENT: update_initial_measurement(); break;
    case LearnedWorkloadModes::COMMUNICATION_WARMUP: update_communication_warmup(); break;
    case LearnedWorkloadModes::SEARCH: update_search(); break;
    case LearnedWorkloadModes::TWEAKING: update_tweaking(); break;
    default: std::cout << "Unkown learned workload mode: " << mode << std::endl; break; // TODO Error management
  }
  measurement.start();
}

void LearnedWorkload::stop() {
  // std::cout << "LearnedWorkload::stop entering" << std::endl;
  measurement.stop();
  // std::cout << "LearnedWorkload::stop leaving" << std::endl;
}

bool LearnedWorkload::is_ready() {
  return mode >= LearnedWorkloadModes::COMMUNICATION_WARMUP && long_enough();
}

unsigned int LearnedWorkload::get_frequency() {
  return current_frequency;
}

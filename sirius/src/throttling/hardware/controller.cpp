// Standard library
#include <iostream>

// Project include
#include "controller.hpp"
#include "scheduler.hpp"

NOOPController::NOOPController() {}

NOOPController::~NOOPController() {}

void NOOPController::start() {}

void NOOPController::stop() {}

ThrottlingController::ThrottlingController(std::string name, Workload* w): workload_name(name), workload(w) {
  FrequencyScheduler& scheduler = FrequencyScheduler::get_default();
  scheduler.register_workload(workload_name, workload);
  started = false;
  stopped = false;
}

ThrottlingController::~ThrottlingController() {}

void ThrottlingController::start() {
  // std::cout << "ThrottlingController::start called for workload " << workload_name << std::endl;
  if (started) {
    // We are still in the region of this controller, so we should not restart it.
    std::cout << "ThrottlingController::start controller already started" << std::endl;
    return;
  }
  FrequencyScheduler& scheduler = FrequencyScheduler::get_default();
  scheduler.schedule_throttling(workload_name);
  started = true;
}

void ThrottlingController::stop() {
  // std::cout << "ThrottlingController::stop called for workload " << workload_name << std::endl;
  if (stopped) {
    // We are outside the region of this controller, so we should not stop it again.
    std::cout << "ThrottlingController::stop controller already stopped" << std::endl;
    return;
  }
  FrequencyScheduler& scheduler = FrequencyScheduler::get_default();
  scheduler.schedule_reset(workload_name);
  stopped = true;
}

ComputeModeController::ComputeModeController(std::string name, ComputeMode mode):
  ThrottlingController(name, new ConstantFrequencyWorkload(mode.get_frequency())),
  mode(mode) {}

ComputeModeController::~ComputeModeController() {}

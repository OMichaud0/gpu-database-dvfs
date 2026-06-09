// Standard library
#include <fstream>
#include <iomanip>
#include <ios>
#include <iostream>
#include <vector>

// Project include
#include "frequency_measurement.hpp"
#include "throttling_config.hpp"

class FrequencyMeasurementThread {
  private:
    std::atomic_bool* termination_signal;
    gpu_frequency_measurement_t measurement_config;
    int max_in_stream;
    uint64_t max_duration_ms;
    std::vector<cudaEvent_t> events;

  public:
    FrequencyMeasurementThread(std::atomic_bool* termination_flag, gpu_frequency_measurement_t measurement_config);
    ~FrequencyMeasurementThread();

  private:
    static void start(std::atomic_bool* termination_flag, gpu_frequency_measurement_t measurement_config);

    void wait_next(int event_idx);
    void start_next();
    void record_next(int event_idx);
    void loop();

  public:
    static std::thread construct_and_start(std::atomic_bool* termination_flag, gpu_frequency_measurement_t measurement_config);

    void run();

};

FrequencyMeasurementThread::FrequencyMeasurementThread(
  std::atomic_bool* termination_flag,
  gpu_frequency_measurement_t measurement_config):
  termination_signal(termination_flag),
  measurement_config(measurement_config) {
  max_in_stream = 2;
  max_duration_ms = 50;
  events.resize(max_in_stream);
  for (int i = 0; i < max_in_stream; i++) {
    cudaEventCreateWithFlags(&events[i], cudaEventBlockingSync);
  }
  for (int i = 0; i < max_in_stream; i++) {
    cudaEventRecord(events[i], measurement_config.stream);
  }
}

FrequencyMeasurementThread::~FrequencyMeasurementThread() {}

void FrequencyMeasurementThread::start(
  std::atomic_bool* termination_flag,
  gpu_frequency_measurement_t measurement_config) {
  std::cout << "(frequency measurement thread) Constructing object" << std::endl;
  FrequencyMeasurementThread s(termination_flag, measurement_config);
  std::cout << "(frequency measurement thread) Constructed object" << std::endl;
  s.run();
}

std::thread FrequencyMeasurementThread::construct_and_start(
  std::atomic_bool* termination_flag,
  gpu_frequency_measurement_t measurement_config) {
  std::cout << "Contructing and starting scheduler thread" << std::endl;
  std::thread t(FrequencyMeasurementThread::start, termination_flag, measurement_config);
  while (!termination_flag->load()) {}
  *termination_flag = false;
  return t;
}

void FrequencyMeasurementThread::wait_next(int event_idx) {
  cudaEventSynchronize(events[event_idx]);
}

void FrequencyMeasurementThread::record_next(int event_idx) {
  cudaEventRecord(events[event_idx], measurement_config.stream);
}

void FrequencyMeasurementThread::loop() {
  int i = 0;
  uint64_t iter_per_period = max_duration_ms * 1000 / measurement_config.kernel_config.resolution_us;
  if (max_duration_ms * 1000 % measurement_config.kernel_config.resolution_us != 0) iter_per_period++;
  uint64_t num_iterations_left = measurement_config.num_iterations;
  while (num_iterations_left > 0 && !termination_signal->load()) {
    wait_next(i);
    uint64_t num_iter = num_iterations_left >= iter_per_period ? iter_per_period : num_iterations_left;
    gpu_frequency_measurement_kernel_config_t k_config = new_kernel_config(
      measurement_config.kernel_config.resolution_us,
      num_iter,
      measurement_config.kernel_config.clock_values + (measurement_config.kernel_config.num_iterations - num_iterations_left),
      measurement_config.kernel_config.timestamps + (measurement_config.kernel_config.num_iterations - num_iterations_left)    );
    start_gpu_frequency_measurement(measurement_config.stream, k_config);
    num_iterations_left -= num_iter;
    record_next(i);
    i = (i + 1) % max_in_stream;
  }
}

void FrequencyMeasurementThread::run() {
  std::cout << "(frequency measurement thread) Entering ready barrier" << std::endl;
  *termination_signal = true;
  while (termination_signal->load()) {}
  std::cout << "(frequency measurement thread) Leaving ready barrier" << std::endl;
  loop();
  std::cout << "(frequency measurement thread) Leaving loop and shutting down" << std::endl;
}

/*
################################################################################
################################################################################
FrequencyMeasurement
*/

FrequencyMeasurement::FrequencyMeasurement() {
  measurement_config = new_gpu_frequency_measurement(
    ThrottlingConfig::get().frequency_measurement_duration_s,
    ThrottlingConfig::get().frequency_measurement_resolution_us
  );
  output_filename = "frequency_measurements.csv";
  num_calls = 0;
  started = false;
  termination_flag = false;
}

void FrequencyMeasurement::start_measurement() {
  if (!started && num_calls >= 0) {
    measurement_thread = FrequencyMeasurementThread::construct_and_start(&termination_flag, measurement_config);
    started = true;
  }
  num_calls++;
}

void FrequencyMeasurement::start() {
  if (ThrottlingConfig::get().enable_frequency_measurement) {
    FrequencyMeasurement& m = FrequencyMeasurement::get();
    m.start_measurement();
  }
}

void write_uint64(std::ostream& out, uint64_t val) {
  out << val;
}

void write_double(std::ostream& out, double val) {
  const int default_precision{out.precision()};
  out << std::fixed << std::setprecision(2) << val;
  out << std::defaultfloat << std::setprecision(default_precision);
}

FrequencyMeasurement::~FrequencyMeasurement() {
  termination_flag = true;
  measurement_thread.join();
  finalize_gpu_frequency_measurement(measurement_config);

  std::ofstream out(output_filename);

  out << "time_us,cycle_count,estimated_frequency_MHz" << std::endl;

  uint64_t time = 0;
  for (int i = 0; i < measurement_config.num_measurements; i++) {
    time += measurement_config.time_diffs[i];
    uint64_t cycle_count = measurement_config.cycle_counts[i];
    double estimated_frequency = ((double) cycle_count) / measurement_config.time_diffs[i]; // By using microseconds, the units work out to compute MHz using a simple division

    write_uint64(out, time);
    out << ",";
    write_uint64(out, cycle_count);
    out << ",";
    write_double(out, estimated_frequency);
    out << std::endl;
  }
}

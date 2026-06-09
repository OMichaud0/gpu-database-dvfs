#ifndef FREQUENCY_MEASUREMENT_HPP
#define FREQUENCY_MEASUREMENT_HPP

// Standard library
#include <atomic>
#include <string>
#include <thread>

// Project include
#include "gpu_frequency.cuh"

class FrequencyMeasurement {
  private:
    bool started;
    gpu_frequency_measurement_t measurement_config;
    std::string output_filename;
    std::atomic_bool termination_flag;
	  int num_calls;
    std::thread measurement_thread;

  private:
    void start_measurement();

  public:
    static FrequencyMeasurement& get() {
      static FrequencyMeasurement m;
      return m;
    }

    static void start();

  public:
    FrequencyMeasurement();
    FrequencyMeasurement(FrequencyMeasurement const&) = delete;
    ~FrequencyMeasurement();
};

#endif

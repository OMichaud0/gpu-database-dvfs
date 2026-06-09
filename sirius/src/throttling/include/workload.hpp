#ifndef WORKLOAD_HPP
#define WORKLOAD_HPP

// Standard library
#include <string>

// Project include
#include "gpu.hpp"
#include "measurements.hpp"
#include "range_search.hpp"

class Workload {
  public:
    virtual ~Workload() {};

    virtual void start() = 0;
    virtual void stop() = 0;
    virtual bool is_ready() = 0;
    virtual unsigned int get_frequency() = 0;

};

class ConstantFrequencyWorkload : public Workload {
  protected:
    GPU gpu;
    unsigned int frequency;
    
    ConstantFrequencyWorkload();

  public:
    ConstantFrequencyWorkload(unsigned int frequency);

    void start();
    void stop();
    bool is_ready();
    unsigned int get_frequency();
};

class MinFrequencyWorkload : public ConstantFrequencyWorkload {
  public:
    MinFrequencyWorkload();
};

class MaxFrequencyWorkload : public ConstantFrequencyWorkload {
  public:
    MaxFrequencyWorkload();
};

enum LearnedWorkloadModes {
  WARMUP = 0,
  INITIAL_MEASUREMENT,
  COMMUNICATION_WARMUP,
  SEARCH,
  TWEAKING,
};

class LearnedWorkload : public Workload {
  public:
    std::string name;
  
  private:
    GPU gpu;

    LearnedWorkloadModes mode;
    int num_warmup_steps;
    int num_measurement_steps;
    int num_communication_warmup_steps;

    double reference_timing;
    double timing_threshold;

    AveragedCudaTimingMeasurement measurement;
    std::vector<unsigned int> supported_frequencies;
    unsigned int current_frequency;

    RangeSearch* search;

    double min_length_ms;

    bool stabilized_last_mile_search;
  
  public:
    LearnedWorkload(
      std::string name,
      int num_warmup_steps = 5,
      int num_measurement_steps = 5,
      int num_communication_warmup_steps = 5,
      double timing_threshold = 0.05,
      double min_length_ms = 25.0,
      bool stabilized_last_mile_search = false
    );
    ~LearnedWorkload();

  private:
    void update_warmup();
    void update_initial_measurement();
    void update_communication_warmup();
    void update_search();
    void update_tweaking();
    bool within_threshold(double cur_timing);
    void search_update_frequency();
    void search_update();
    bool long_enough();
  
  public:
    void start();
    void stop();
    bool is_ready();
    unsigned int get_frequency();
};

#endif
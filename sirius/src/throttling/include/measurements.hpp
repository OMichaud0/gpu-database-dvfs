#ifndef MEASUREMENTS_HPP
#define MEASUREMENTS_HPP

// Standard library
#include <chrono>

// External libraries
#include <cuda_runtime_api.h>

// Project include
#include "gpu.hpp"

class CPUTimingMeasurement {
  private:
    std::chrono::high_resolution_clock::time_point start_ts;
    std::chrono::high_resolution_clock::time_point end_ts;
    bool start_recorded;
    bool end_recorded;

  public:
    CPUTimingMeasurement();
    ~CPUTimingMeasurement();

    bool is_measurement_started();
    bool is_measurement_done();
    double get();

    void reset();
    void start();
    void stop();
};

class CudaTimingMeasurement {
  private:
    cudaStream_t stream;
    cudaEvent_t start_event;
    cudaEvent_t end_event;
    bool start_event_recorded;
    bool end_event_recorded;

  public:
    CudaTimingMeasurement(cudaStream_t stream = (cudaStream_t)0);
    ~CudaTimingMeasurement();

    bool is_measurement_started();
    bool is_measurement_done();
    float get();

    void reset();
    void start();
    void stop();
};

class GPUEnergyMeasurement {
  private:
    GPU gpu;
    unsigned long long start_energy;
    unsigned long long end_energy;
    bool start_recorded;
    bool end_recorded;
  
  public:
    GPUEnergyMeasurement();
    GPUEnergyMeasurement(unsigned int nvml_index);
    ~GPUEnergyMeasurement();

    bool is_measurement_started();
    bool is_measurement_done();
    unsigned long long get();

    void reset();
    void start();
    void stop();
};

// TODO This should be moved to a util package.
class RunningAverage {
  private:
    double average;
    int n;
  
  public:
    RunningAverage();

    void reset();
    void update(double value);

    double get();
    int get_num_samples();

};

class AveragedCudaTimingMeasurement {
  private:
    CudaTimingMeasurement measurement;
    RunningAverage average;
  
  private:
    void record();
  
  public:
    AveragedCudaTimingMeasurement(cudaStream_t stream = (cudaStream_t)0);
    ~AveragedCudaTimingMeasurement();

    void reset();
    void start();
    void stop();

    double get();
    int get_num_measurements();
};

#endif
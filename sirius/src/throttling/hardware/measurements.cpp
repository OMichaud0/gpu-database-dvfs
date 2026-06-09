// Standard library
#include <iostream>

// Project include
#include "measurements.hpp"

/*
################################################################################
################################################################################
CPUTimingMeasurement
*/

CPUTimingMeasurement::CPUTimingMeasurement(): start_recorded(false), end_recorded(false) {}

CPUTimingMeasurement::~CPUTimingMeasurement() {}

void CPUTimingMeasurement::reset() {
  start_recorded = false;
  end_recorded = false;
}

bool CPUTimingMeasurement::is_measurement_started() {
  return start_recorded && !end_recorded;
}

bool CPUTimingMeasurement::is_measurement_done() {
  return start_recorded && end_recorded;
}

void CPUTimingMeasurement::start() {
  if (start_recorded || end_recorded) {
    // TODO Error management
    std::cout << "CPUTimingMeasurement::start measurements already started" << std::endl;
    return;
  }
  start_ts = std::chrono::high_resolution_clock::now();
  start_recorded = true;
}

void CPUTimingMeasurement::stop() {
  if (!is_measurement_started()) {
    // TODO Error management
    std::cout << "CPUTimingMeasurement::stop measurements not started" << std::endl;
    return;
  }
  end_ts = std::chrono::high_resolution_clock::now();
  end_recorded = true;
}

double CPUTimingMeasurement::get() {
  if (!is_measurement_done()) {
    // TODO Error management
    std::cout << "CPUTimingMeasurement: tried to get measurement without start/stop pair" << std::endl;
  }
  std::chrono::microseconds duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end_ts - start_ts);
  double duration_ms = duration_us.count() / 1000.0;
  return duration_ms;
}

/*
################################################################################
################################################################################
CudaTimingMeasurement
*/

CudaTimingMeasurement::CudaTimingMeasurement(cudaStream_t stream /*= (cudaStream_t)0*/):
  stream(stream),
  start_event_recorded(false),
  end_event_recorded(false) {
  cudaError_t err = cudaEventCreateWithFlags(&start_event, cudaEventDefault);
  if (err != cudaSuccess) {
    std::cout << "CudaTimingMeasurement error when create start event: " << cudaGetErrorName(err) << " " << cudaGetErrorString(err) << std::endl;
  }
  err = cudaEventCreateWithFlags(&end_event, cudaEventDefault);
  if (err != cudaSuccess) {
    std::cout << "CudaTimingMeasurement error when create end event: " << cudaGetErrorName(err) << " " << cudaGetErrorString(err) << std::endl;
  }
}

CudaTimingMeasurement::~CudaTimingMeasurement() {
  cudaEventDestroy(start_event);
  cudaEventDestroy(end_event);
}

void CudaTimingMeasurement::reset() {
  start_event_recorded = false;
  end_event_recorded = false;
}

bool CudaTimingMeasurement::is_measurement_started() {
  return start_event_recorded && !end_event_recorded;
}

bool CudaTimingMeasurement::is_measurement_done() {
  return start_event_recorded && end_event_recorded;
}

void CudaTimingMeasurement::start() {
  if (start_event_recorded || end_event_recorded) {
    // TODO Error management
    std::cout << "CudaTimingMeasurement::start measurements already started" << std::endl;
    return;
  }
  cudaError_t err = cudaEventRecord(start_event, stream);
  if (err != cudaSuccess) {
    std::cout << "CudaTimingMeasurement::start error while recording cuda event: " << cudaGetErrorName(err) << " " << cudaGetErrorString(err) << std::endl;
  }
  start_event_recorded = true;
}

void CudaTimingMeasurement::stop() {
  if (!is_measurement_started()) {
    // TODO Error management
    std::cout << "CudaTimingMeasurement::stop measurements not started" << std::endl;
    return;
  }
  // std::cout << "CudaTimingMeasurement recording stop event" << std::endl;
  cudaError_t err = cudaEventRecord(end_event);
  if (err != cudaSuccess) {
    std::cout << "CudaTimingMeasurement::stop error while recording cuda event: " << cudaGetErrorName(err) << " " << cudaGetErrorString(err) << std::endl;
  }
  // std::cout << "CudaTimingMeasurement recorded stop event" << std::endl;
  end_event_recorded = true;
}

float CudaTimingMeasurement::get() {
  if (!is_measurement_done()) {
    // TODO Error management
    std::cout << "CudaTimingMeasurement: tried to get measurement without start/stop pair" << std::endl;
  }
  cudaEventSynchronize(end_event);
  float t;
  cudaEventElapsedTime(&t, start_event, end_event);
  return t;
}

/*
################################################################################
################################################################################
GPUEnergyMeasurement
*/

GPUEnergyMeasurement::GPUEnergyMeasurement(): gpu(), start_energy(0), end_energy(0), start_recorded(false), end_recorded(false) {}

GPUEnergyMeasurement::GPUEnergyMeasurement(unsigned int nvml_index): gpu(nvml_index), start_energy(0), end_energy(0), start_recorded(false), end_recorded(false) {}

GPUEnergyMeasurement::~GPUEnergyMeasurement() {}

void GPUEnergyMeasurement::reset() {
  start_recorded = false;
  end_recorded = false;
}

bool GPUEnergyMeasurement::is_measurement_started() {
  return start_recorded && !end_recorded;
}

bool GPUEnergyMeasurement::is_measurement_done() {
  return start_recorded && end_recorded;
}

void GPUEnergyMeasurement::start() {
  if (start_recorded || end_recorded) {
    // TODO Error management
    std::cout << "GPUEnergyMeasurement::start measurements already started" << std::endl;
    return;
  }
  start_energy = gpu.get_total_energy_consumption();
  start_recorded = true;
}

void GPUEnergyMeasurement::stop() {
  if (!is_measurement_started()) {
    // TODO Error management
    std::cout << "GPUEnergyMeasurement::stop measurements not started" << std::endl;
    return;
  }
  end_energy = gpu.get_total_energy_consumption();
  end_recorded = true;
}

unsigned long long GPUEnergyMeasurement::get() {
  if (!is_measurement_done()) {
    // TODO Error management
    std::cout << "GPUEnergyMeasurement: tried to get measurement without start/stop pair" << std::endl;
  }
  return end_energy - start_energy;
}

/*
################################################################################
################################################################################
AveragedCudaTimingMeasurement
*/

RunningAverage::RunningAverage() {
  average = 0.0;
  n = 0;
}

void RunningAverage::update(double value) {
  average = (average * n + value) / (n + 1);
  n++;
}

double RunningAverage::get() {
  return average;
}

int RunningAverage::get_num_samples() {
  return n;
}

void RunningAverage::reset() {
  average = 0.0;
  n = 0;
}

AveragedCudaTimingMeasurement::AveragedCudaTimingMeasurement(cudaStream_t stream /*= (cudaStream_t)0*/): measurement(stream) {}

AveragedCudaTimingMeasurement::~AveragedCudaTimingMeasurement() {}

void AveragedCudaTimingMeasurement::reset() {
  measurement.reset();
  average.reset();
}

void AveragedCudaTimingMeasurement::record() {
  float t = measurement.get();
  average.update(t);
  measurement.reset();
  // std::cout << "AveragedCudaTimingMeasurement: recorded " << t << "ms" << std::endl;
}

void AveragedCudaTimingMeasurement::start() {
  if (measurement.is_measurement_done()) {
    record();
  }
  measurement.start();
}

void AveragedCudaTimingMeasurement::stop() {
  measurement.stop();
}

double AveragedCudaTimingMeasurement::get() {
  return average.get();
}

int AveragedCudaTimingMeasurement::get_num_measurements() {
  return average.get_num_samples();
}

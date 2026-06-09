#ifndef GPU_FREQUENCY_HPP
#define GPU_FREQUENCY_HPP

#include <cstdint>
#include <cuda_runtime.h>

typedef struct gpu_frequency_measurement_kernel_config {
  uint64_t resolution_us;
  uint64_t num_iterations;
  uint64_t* clock_values;
  uint64_t* timestamps;
  // volatile uint32_t* start_flag;
} gpu_frequency_measurement_kernel_config_t;

typedef struct gpu_frequency_measurement {
  uint64_t num_measurements;
  uint64_t num_iterations;

  uint64_t* clock_values;
  uint64_t* timestamps;
  
  uint64_t* cycle_counts;
  uint64_t* time_diffs;

  cudaStream_t stream;

  gpu_frequency_measurement_kernel_config_t kernel_config;
} gpu_frequency_measurement_t;

gpu_frequency_measurement_kernel_config_t new_kernel_config(uint64_t resolution_us, uint64_t num_iterations);
// gpu_frequency_measurement_kernel_config_t new_kernel_config(uint64_t resolution_us, uint64_t num_iterations, uint64_t* clock_values, uint64_t* timestamps, volatile uint32_t* start_flag);
gpu_frequency_measurement_kernel_config_t new_kernel_config(uint64_t resolution_us, uint64_t num_iterations, uint64_t* clock_values, uint64_t* timestamps);
gpu_frequency_measurement_t new_gpu_frequency_measurement(uint64_t duration_s, uint64_t resolution_us); 
void start_gpu_frequency_measurement(gpu_frequency_measurement_t config);
void start_gpu_frequency_measurement(cudaStream_t stream, gpu_frequency_measurement_kernel_config_t config);
void finalize_gpu_frequency_measurement(gpu_frequency_measurement_t config);

#endif

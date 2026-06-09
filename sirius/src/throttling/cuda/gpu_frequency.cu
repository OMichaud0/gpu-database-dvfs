#include <cuda/std/chrono>
#include <iostream>

#include "gpu_frequency.cuh"

void checkCudaError(cudaError_t err) {
  if (err) {
    printf("got CUDA error : %d %s\n %s", err, cudaGetErrorName(err), cudaGetErrorString(err));
    exit(1);
  }
}

typedef struct host_device_latch {
  volatile uint32_t* flag;
} host_device_latch_t;

void checkLastCudaError() {
  cudaError_t err = cudaGetLastError();
  checkCudaError(err);
}

host_device_latch_t new_host_device_latch() {
  host_device_latch_t latch;
  checkCudaError(cudaMallocHost(&latch.flag, sizeof(uint32_t)));
  return latch;
}

void set_latch(host_device_latch_t latch) {
  *latch.flag = 1;
}

__global__ void wait_latch(host_device_latch_t latch) {
  while (!*latch.flag) {}
}

__global__ void dummy_kernel(int* x) {
  if (x != nullptr) {
    *x = 1;
  }
}

__global__ void frequency_measurement_kernel(gpu_frequency_measurement_kernel_config_t config) {
  if (threadIdx.x || threadIdx.y || threadIdx.z) {
    return;
  }
  // uint32_t smid;
  // asm volatile("mov.u32 %0, %%smid;" : "=r"(smid));
  // if (smid != 0) {
  //   while(!*config.start_flag) {}
  //   return;
  // }
  // *config.start_flag = 1;
  for (uint64_t i = 0; i < config.num_iterations; i++) {
    uint64_t count = clock64();
    cuda::std::chrono::high_resolution_clock::time_point now = cuda::std::chrono::high_resolution_clock::now();
    cuda::std::chrono::high_resolution_clock::time_point end = now + cuda::std::chrono::microseconds(config.resolution_us);
    config.clock_values[i] = count;
    config.timestamps[i] = cuda::std::chrono::duration_cast<cuda::std::chrono::microseconds>(now.time_since_epoch()).count();
    while(cuda::std::chrono::high_resolution_clock::now() < end) {}
  }
  // *config.start_flag = 0;
}

gpu_frequency_measurement_kernel_config_t new_kernel_config(
  uint64_t resolution_us,
  uint64_t num_iterations
) {
  gpu_frequency_measurement_kernel_config_t config;

  config.resolution_us = resolution_us;
  config.num_iterations = num_iterations;

  checkCudaError(cudaMalloc(reinterpret_cast<void**>(&config.clock_values), config.num_iterations * sizeof(uint64_t)));
  checkCudaError(cudaMalloc(reinterpret_cast<void**>(&config.timestamps), config.num_iterations * sizeof(uint64_t)));

  return config;
}

gpu_frequency_measurement_kernel_config_t new_kernel_config(
  uint64_t resolution_us,
  uint64_t num_iterations,
  uint64_t* clock_values,
  uint64_t* timestamps
) {
  gpu_frequency_measurement_kernel_config_t config;

  config.resolution_us = resolution_us;
  config.num_iterations = num_iterations;

  config.clock_values = clock_values;
  config.timestamps = timestamps;

  return config;
}

gpu_frequency_measurement_t new_gpu_frequency_measurement(
  uint64_t duration_s,
  uint64_t resolution_us
) {
  uint64_t duration_us = duration_s * 1000000;
  uint64_t num_iterations = duration_us / resolution_us;
  if (duration_us % resolution_us != 0) num_iterations++;

  uint64_t num_measurements = num_iterations - 1;

  gpu_frequency_measurement_t m;
  m.num_iterations = num_iterations;
  m.num_measurements = num_measurements;

  checkCudaError(cudaMallocHost(&m.clock_values, m.num_iterations * sizeof(uint64_t)));
  checkCudaError(cudaMallocHost(&m.timestamps, m.num_iterations * sizeof(uint64_t)));

  m.cycle_counts = (uint64_t*) malloc(m.num_measurements * sizeof(uint64_t));
  m.time_diffs = (uint64_t*) malloc(m.num_measurements * sizeof(uint64_t));

  checkCudaError(cudaStreamCreateWithFlags(&m.stream, cudaStreamNonBlocking));

  m.kernel_config = new_kernel_config(resolution_us, m.num_iterations);

  return m;
}

void run_dummy(cudaStream_t stream) {
  dim3 grid(80);
  dim3 block(32);
  dummy_kernel<<<grid, block, 0, stream>>>(0);
  checkLastCudaError();
  cudaStreamSynchronize(stream);
  checkLastCudaError();
}

// void start_gpu_frequency_measurement(gpu_frequency_measurement_t config) {
//   run_dummy(config.stream);
//   int device_id;
//   cudaDeviceProp props;
//   checkCudaError(cudaGetDevice(&device_id));
//   checkCudaError(cudaGetDeviceProperties(&props, device_id));
//   dim3 grid(1);
//   dim3 block(1);
//   std::cout << "concurrentKernels: " << props.concurrentKernels << std::endl;
//   std::cout << "Starting gpu frequency measurement on stream " << config.stream << std::endl;
//   frequency_measurement_kernel<<<grid, block, 0, config.stream>>>(config.kernel_config);
//   checkLastCudaError();
// }

// void start_gpu_frequency_measurement(gpu_frequency_measurement_t config) {
//   run_dummy(config.stream);
//   int device_id;
//   cudaDeviceProp props;
//   checkCudaError(cudaGetDevice(&device_id));
//   checkCudaError(cudaGetDeviceProperties(&props, device_id));
//   dim3 grid(1);
//   dim3 block(1);
//   std::cout << "concurrentKernels: " << props.concurrentKernels << std::endl;
//   std::cout << "Starting gpu frequency measurement on stream " << config.stream << std::endl;
//   host_device_latch_t latch = new_host_device_latch(); // TODO this is a memory leak as the ptr is never freed, but for 4 bytes, it's worth it for debugging
//   checkLastCudaError();
//   wait_latch<<<grid, block, 0, config.stream>>>(latch);
//   uint64_t num_iterations_per_100ms = 1000000ULL / config.kernel_config.resolution_us;
//   if (1000000ULL % config.kernel_config.resolution_us != 0) num_iterations_per_100ms++;
//   uint64_t num_iterations_left = config.num_iterations;
//   while (num_iterations_left > 0) {
//     uint64_t num_iter = num_iterations_left >= num_iterations_per_100ms ? num_iterations_per_100ms : num_iterations_left;
//     gpu_frequency_measurement_kernel_config_t k_config = new_kernel_config(
//       config.kernel_config.resolution_us,
//       num_iter,
//       config.kernel_config.clock_values + (config.kernel_config.num_iterations - num_iterations_left),
//       config.kernel_config.timestamps + (config.kernel_config.num_iterations - num_iterations_left)
//     );
//     frequency_measurement_kernel<<<grid, block, 0, config.stream>>>(k_config);
//     checkLastCudaError();
//   }
//   set_latch(latch);
// }

void start_gpu_frequency_measurement(cudaStream_t stream, gpu_frequency_measurement_kernel_config_t config) {
  // int device_id;
  // cudaDeviceProp props;
  // checkCudaError(cudaGetDevice(&device_id));
  // checkCudaError(cudaGetDeviceProperties(&props, device_id));
  // std::cout << "Starting gpu frequency measurement" << std::endl;
  // dim3 grid(props.multiProcessorCount);
  dim3 grid(1);
  dim3 block(1);
  frequency_measurement_kernel<<<grid, block, 0, stream>>>(config);
  checkLastCudaError();
}

void transfer_data(gpu_frequency_measurement_t config) {
  checkCudaError(cudaMemcpyAsync(config.clock_values, config.kernel_config.clock_values, config.num_iterations * sizeof(uint64_t), cudaMemcpyDeviceToHost, config.stream));
  checkCudaError(cudaMemcpyAsync(config.timestamps, config.kernel_config.timestamps, config.num_iterations * sizeof(uint64_t), cudaMemcpyDeviceToHost, config.stream));
  cudaStreamSynchronize(config.stream);
}

void compute_cycle_counts(gpu_frequency_measurement_t config) {
  for (uint64_t i = 0; i < config.num_measurements; i++) {
    config.cycle_counts[i] = config.clock_values[i + 1] - config.clock_values[i];
  }
}

void compute_time_diffs(gpu_frequency_measurement_t config) {
  for (uint64_t i = 0; i < config.num_measurements; i++) {
    config.time_diffs[i] = config.timestamps[i + 1] - config.timestamps[i];
  }
}

void finalize_gpu_frequency_measurement(gpu_frequency_measurement_t config) {
  transfer_data(config);
  compute_cycle_counts(config);
  compute_time_diffs(config);
}

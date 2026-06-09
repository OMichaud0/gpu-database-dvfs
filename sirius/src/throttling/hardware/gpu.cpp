// Standard library
#include <algorithm>
#include <iostream>

// External libraries
#include "cuda_runtime_api.h"

// Project include
#include "gpu.hpp"

GPU::GPU() {
  int cuda_index;
  cudaError_t cuda_err = cudaGetDevice(&cuda_index);
  if (cuda_err != cudaSuccess) {
    // TODO Error management
    std::cout << "Error while creating GPU with default CUDA device: " <<
      cudaGetErrorName(cuda_err) << " " <<
      cudaGetErrorString(cuda_err) << std::endl;
  }
  char bus_id[16];
  int bus_id_max_length = 16;
  cuda_err = cudaDeviceGetPCIBusId(bus_id, bus_id_max_length, cuda_index);
  if (cuda_err != cudaSuccess) {
    // TODO Error management
    std::cout << "Error while creating GPU with default CUDA device: " <<
      cudaGetErrorName(cuda_err) << " " <<
      cudaGetErrorString(cuda_err) << std::endl;
  }
  nvmlReturn_t ret = nvmlInit_v2();
  if (ret != NVML_SUCCESS) {
    // TODO Error managment
    std::cout << "Error while creating GPU with default CUDA device: " << nvmlErrorString(ret) << std::endl;
  }
  ret = nvmlDeviceGetHandleByPciBusId_v2(bus_id, &handle);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while creating GPU with default CUDA device: " << nvmlErrorString(ret) << std::endl;
  }
}

GPU::GPU(unsigned int nvml_index): index(nvml_index) {
  nvmlReturn_t ret = nvmlInit_v2();
  if (ret != NVML_SUCCESS) {
    // TODO Error managment
    std::cout << "Error while creating GPU with default CUDA device: " << nvmlErrorString(ret) << std::endl;
  }
  ret = nvmlDeviceGetHandleByIndex_v2(index, &handle);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while creating GPU: " << nvmlErrorString(ret) << std::endl;
  }
}

unsigned int GPU::get_sm_frequency() {
  unsigned int f;
  nvmlReturn_t ret = nvmlDeviceGetClock(handle, NVML_CLOCK_SM, NVML_CLOCK_ID_CURRENT, &f);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting GPU SM frequency: " << nvmlErrorString(ret) << std::endl;
  }
  return f;
}

unsigned int GPU::get_memory_frequency() {
  unsigned int f;
  nvmlReturn_t ret = nvmlDeviceGetClock(handle, NVML_CLOCK_MEM, NVML_CLOCK_ID_CURRENT, &f);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting GPU memory frequency: " << nvmlErrorString(ret) << std::endl;
  }
  return f;
}

std::vector<unsigned int> GPU::get_supported_graphics_clocks(int mem_frequency) {
  unsigned int buf_size = 256;
  unsigned int count;
  std::vector<unsigned int> clocks;
  nvmlReturn_t ret;
  do {
    count = buf_size;
    clocks.resize(count);
    ret = nvmlDeviceGetSupportedGraphicsClocks(handle, mem_frequency, &count, clocks.data());
    buf_size *= 2;
  } while (ret == NVML_ERROR_INSUFFICIENT_SIZE);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting supported graphics clocks: " << nvmlErrorString(ret) << std::endl;
  }
  clocks.resize(count);
  std::sort(clocks.begin(), clocks.end());
  return clocks;
}

std::vector<unsigned int> GPU::get_supported_memory_clocks() {
  unsigned int buf_size = 256;
  unsigned int count;
  std::vector<unsigned int> clocks;
  nvmlReturn_t ret;
  do {
    count = buf_size;
    clocks.resize(count);
    ret = nvmlDeviceGetSupportedMemoryClocks(handle, &count, clocks.data());
    buf_size *= 2;
  } while (ret == NVML_ERROR_INSUFFICIENT_SIZE);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting supported memory clocks: " << nvmlErrorString(ret) << std::endl;
  }
  clocks.resize(count);
  std::sort(clocks.begin(), clocks.end());
  return clocks;
}

unsigned int GPU::get_min_supported_memory_clock() {
  std::vector<unsigned int> clocks = get_supported_memory_clocks();
  return *std::min_element(clocks.begin(), clocks.end());
}

unsigned int GPU::get_max_supported_memory_clock() {
  std::vector<unsigned int> clocks = get_supported_memory_clocks();
  return *std::max_element(clocks.begin(), clocks.end());
}

unsigned int GPU::get_min_supported_graphics_clock(int mem_frequency) {
  std::vector<unsigned int> clocks = get_supported_graphics_clocks(mem_frequency);
  return *std::min_element(clocks.begin(), clocks.end());
}

unsigned int GPU::get_min_supported_graphics_clock() {
  return get_min_supported_graphics_clock(get_min_supported_memory_clock());
}

unsigned int GPU::get_min_currently_supported_graphics_clock() {
  return get_min_supported_graphics_clock(get_memory_frequency());
}

unsigned int GPU::get_max_supported_graphics_clock(int mem_frequency) {
  std::vector<unsigned int> clocks = get_supported_graphics_clocks(mem_frequency);
  return *std::max_element(clocks.begin(), clocks.end());
}

unsigned int GPU::get_max_supported_graphics_clock() {
  return get_max_supported_graphics_clock(get_max_supported_memory_clock());
}

unsigned int GPU::get_max_currently_supported_graphics_clock() {
  return get_max_supported_graphics_clock(get_memory_frequency());
}

std::vector<unsigned int> GPU::get_currently_supported_graphics_clock() {
  return get_supported_graphics_clocks(get_memory_frequency());
}

unsigned long long GPU::get_total_energy_consumption() {
  unsigned long long e;
  nvmlReturn_t ret = nvmlDeviceGetTotalEnergyConsumption(handle, &e);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting energy consumption: " << nvmlErrorString(ret) << std::endl;
  }
  return e;
}

unsigned int GPU::get_curr_pcie_link_generation() {
  unsigned int pcie_link_gen;
  nvmlReturn_t ret = nvmlDeviceGetCurrPcieLinkGeneration(handle, &pcie_link_gen);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting current pcie link generation: " << nvmlErrorString(ret) << std::endl;
  }
  return pcie_link_gen;
}

unsigned int GPU::get_curr_pcie_link_width() {
  unsigned int pcie_link_width;
  nvmlReturn_t ret = nvmlDeviceGetCurrPcieLinkWidth(handle, &pcie_link_width);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting current pcie link width: " << nvmlErrorString(ret) << std::endl;
  }
  return pcie_link_width;
}

unsigned int GPU::get_pcie_speed() {
  unsigned int pcie_speed;
  nvmlReturn_t ret = nvmlDeviceGetPcieSpeed(handle, &pcie_speed);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while getting pcie speed: " << nvmlErrorString(ret) << std::endl;
  }
  return pcie_speed;
}

void GPU::set_gpu_locked_clocks(unsigned int min_frequency, unsigned int max_frequency) {
  nvmlReturn_t ret = nvmlDeviceSetGpuLockedClocks(handle, min_frequency, max_frequency);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while setting GPU locked clocks: " << nvmlErrorString(ret) << std::endl;
  }
}

void GPU::set_gpu_locked_clocks_force(unsigned int frequency) {
  set_gpu_locked_clocks(frequency, frequency);
}

void GPU::reset_gpu_locked_clocks() {
  nvmlReturn_t ret = nvmlDeviceResetGpuLockedClocks(handle);
  if (ret != NVML_SUCCESS) {
    // TODO Error management
    std::cout << "Error while resetting supported graphics clocks: " << nvmlErrorString(ret) << std::endl;
  }
}

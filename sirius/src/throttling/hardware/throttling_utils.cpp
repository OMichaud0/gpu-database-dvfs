// Standard library
#include <iostream>

// Project includes
#include "built_in_workloads.hpp"
#include "scheduler.hpp"
#include "throttling_utils.hpp"

GPU ThrottlingUtils::gpu;

uint64_t ThrottlingUtils::get_gpu_pcie_bandwidth_bytes_per_ms() {
  // Consider caching these values in the future if recurrent calls to NVML are expensive
  uint64_t per_lane_mbps = gpu.get_pcie_speed();
  uint64_t link_width = gpu.get_curr_pcie_link_width();
  uint64_t bytes_per_second = (per_lane_mbps / 8) * 1000 * 1000 * link_width;
  // std::cout << "ThrottlingUtils::get_gpu_pcie_bandwidth_bytes_per_ms per_lane_mbps(" << per_lane_mbps << ") link_width(" << link_width << " bytes_per_second(" << bytes_per_second << ")" << std::endl;
  return bytes_per_second / 1000;
}

double ThrottlingUtils::estimate_transfer_time_ms(uint64_t num_bytes, double link_expected_max_usage) {
  uint64_t max_bytes_per_ms = get_gpu_pcie_bandwidth_bytes_per_ms();
  double expected_max_achievable_bytes_per_ms = max_bytes_per_ms * link_expected_max_usage;
  double transfer_time = num_bytes / expected_max_achievable_bytes_per_ms;
  // std::cout << "ThrottlingUtils::estimate_transfer_time_ms max_bytes_per_ms(" << max_bytes_per_ms << ") expected_max_achievable_bytes_per_ms(" << expected_max_achievable_bytes_per_ms << ") num_bytes(" << num_bytes << ") transfer_time(" << transfer_time << ")" << std::endl;
  return transfer_time;
}

bool ThrottlingUtils::memcpy_throttling(uint64_t num_bytes, double min_transfer_time_ms, double link_expected_max_usage_ratio) {
  double estimated_transfer_time_ms = estimate_transfer_time_ms(num_bytes, link_expected_max_usage_ratio);
  if (estimated_transfer_time_ms < min_transfer_time_ms) {
    return false;
  }
  // std::cout << "ThrottlingUtils::memcpy_throttling throttling memcpy of " << num_bytes << "B with estimated transfer of " << estimated_transfer_time_ms << "ms" << std::endl;
  FrequencyScheduler& s = FrequencyScheduler::get_default();
  s.schedule_throttling(BuiltInWorkload::get_memcpy_workload().get_name());
  return true;
}

void ThrottlingUtils::memcpy_reset(bool reset) {
  if (reset) {
    FrequencyScheduler& s = FrequencyScheduler::get_default();
    s.schedule_reset(BuiltInWorkload::get_memcpy_workload().get_name());
  }
}

bool ThrottlingUtils::host_to_device_memcpy_throttling(uint64_t num_bytes) {
  return memcpy_throttling(num_bytes, h_to_d_min_transfer_time_ms, h_to_d_usage_ratio);
}

bool ThrottlingUtils::device_to_host_memcpy_throttling(uint64_t num_bytes) {
  return memcpy_throttling(num_bytes, d_to_h_min_transfer_time_ms, d_to_h_usage_ratio);
}

void ThrottlingUtils::host_to_device_memcpy_reset(bool reset) {
  memcpy_reset(reset);
}

void ThrottlingUtils::device_to_host_memcpy_reset(bool reset) {
  memcpy_reset(reset);
}

void ThrottlingUtils::idle_throttling() {
  // std::cout << "ThrottlingUtils::idle_throttling entering" << std::endl;
  FrequencyScheduler& s = FrequencyScheduler::get_default();
  s.schedule_throttling(BuiltInWorkload::get_idle_workload().get_name());
  // std::cout << "ThrottlingUtils::idle_throttling leaving" << std::endl;
}

void ThrottlingUtils::idle_reset() {
  // std::cout << "ThrottlingUtils::idle_reset entering" << std::endl;
  FrequencyScheduler& s = FrequencyScheduler::get_default();
  // std::cout << "ThrottlingUtils::idle_reset got default throttling scheduler" << std::endl;
  BuiltInWorkload& w = BuiltInWorkload::get_idle_workload();
  // std::cout << "ThrottlingUtils::idle_reset got built-in idle workload" << std::endl;
  s.schedule_reset(w.get_name());
  // std::cout << "ThrottlingUtils::idle_reset leaving" << std::endl;
}

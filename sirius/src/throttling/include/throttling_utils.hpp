#ifndef THROTTLING_UTILS_HPP
#define THROTTLING_UTILS_HPP

// Standard library
#include <cstdint>

// Project includes
#include "gpu.hpp"

class ThrottlingUtils {
  private:
    static GPU gpu;
    static constexpr double h_to_d_min_transfer_time_ms = 50.0;
    static constexpr double d_to_h_min_transfer_time_ms = 50.0;
    /*
    Ratios below estimated from nvbandwidth test using the command below:
    ./nvbandwidth --testcase host_to_device_memcpy_ce host_to_device_memcpy_sm device_to_host_memcpy_ce device_to_host_memcpy_sm --testSamples 100 --useMean

    The ratio is taken to be roughly 10% faster than the results from nvbandwidth as a conservative margin of error.
    */
    static constexpr double h_to_d_usage_ratio = 0.75;
    static constexpr double d_to_h_usage_ratio = 0.85;
  
    static uint64_t get_gpu_pcie_bandwidth_bytes_per_ms();
    static double estimate_transfer_time_ms(uint64_t num_bytes, double link_expected_max_usage_ratio);
    static bool memcpy_throttling(uint64_t num_bytes, double min_transfer_time_ms, double link_expected_max_usage_ratio);
    static void memcpy_reset(bool reset);
  
  public:
    static bool host_to_device_memcpy_throttling(uint64_t num_bytes);
    static bool device_to_host_memcpy_throttling(uint64_t num_bytes);
    static void host_to_device_memcpy_reset(bool reset);
    static void device_to_host_memcpy_reset(bool reset);

    static void idle_throttling();
    static void idle_reset();
};

#endif
#ifndef THROTTLING_CONFIG_HPP
#define THROTTLING_CONFIG_HPP

#include <cstdint>

class ThrottlingConfig {
  public:
    const bool enable_memcpy_throttling;
    const bool enable_throttling_plan;
    const bool enable_frequency_measurement;
    const uint64_t frequency_measurement_duration_s;
    const uint64_t frequency_measurement_resolution_us;
    const bool enable_force_throttling;
    const bool enable_idle_throttling;
    const unsigned int default_frequency;

  public:
    static ThrottlingConfig& get() {
      static ThrottlingConfig c;
      return c;
    }

  public:
    ThrottlingConfig();
    ThrottlingConfig(ThrottlingConfig const&) = delete;
    ~ThrottlingConfig();
};

#endif

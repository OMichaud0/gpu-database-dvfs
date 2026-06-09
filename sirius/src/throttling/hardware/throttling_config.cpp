// Standard library
#include <cstdlib>
#include <string>

// Project include
#include "throttling_config.hpp"

std::string get_var(std::string name) {
  char* var = std::getenv(name.c_str());
  if (var) {
    return std::string(var);
  }
  return "";
}

bool get_bool_var(std::string name) {
  std::string str_var = get_var(name);
  if (str_var == "true") {
    return true;
  }
  return false;
}

uint64_t get_uint64_t_var(std::string name) {
  std::string str_var = get_var(name);
  if (str_var == "") {
    return 0;
  }
  return std::stoull(str_var);
}

unsigned int get_unsigned_int_var(std::string name) {
  std::string str_var = get_var(name);
  if (str_var == "") {
    return 0;
  }
  return std::stoul(str_var);
}

ThrottlingConfig::ThrottlingConfig():
  enable_memcpy_throttling(get_bool_var("ENABLE_MEMCPY_THROTTLING")),
  enable_throttling_plan(get_bool_var("ENABLE_THROTTLING_PLAN")),
  enable_frequency_measurement(get_bool_var("ENABLE_FREQUENCY_MEASUREMENT")),
  frequency_measurement_duration_s(get_uint64_t_var("FREQUENCY_MEASUREMENT_DURATION_S")),
  frequency_measurement_resolution_us(get_uint64_t_var("FREQUENCY_MEASUREMENT_RESOLUTION_US")),
  enable_force_throttling(get_bool_var("ENABLE_FORCE_THROTTLING")),
  enable_idle_throttling(get_bool_var("ENABLE_IDLE_THROTTLING")),
  default_frequency(get_unsigned_int_var("DEFAULT_FREQUENCY")) {}

ThrottlingConfig::~ThrottlingConfig() {}

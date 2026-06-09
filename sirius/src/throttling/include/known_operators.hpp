#ifndef KNOWN_OPERATOR_HPP
#define KNOWN_OPERATOR_HPP

// Standard library
#include <map>
#include <memory>
#include <string>

// Project include
#include <compute_mode.hpp>

class KnownOperators {
  private:
    static const std::map<std::string, std::shared_ptr<ComputeMode>> operator_compute_modes;
  
  public:
    static std::shared_ptr<ComputeMode> get_operator_compute_mode(std::string operator_name);
    static ComputeMode::Mode get_operator_mode(std::string operator_name);
    static unsigned int get_operator_frequency(std::string operator_name);
};

#endif
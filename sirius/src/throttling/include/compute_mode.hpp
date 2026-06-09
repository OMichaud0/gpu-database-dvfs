#ifndef COMPUTE_MODE_HPP
#define COMPUTE_MODE_HPP

// Standard library
#include <array>
#include <cstdint>
#include <string>

class ComputeMode {
  public:
    enum Mode : uint8_t {
      PCIE_BOUND = 0,
      MEMORY_BOUND,
      BALANCED,
      COMPUTE_BOUND,
      UNKNOWN,
    };
  
  private:
    Mode value;
    unsigned int frequency;
    static const std::array<unsigned int, 5> default_frequencies;
    static const std::array<std::string, 5> names;
  
  private:
    static unsigned int mode_to_frequency(Mode m);
    static std::string mode_to_name(Mode m);
  
  public:
    ComputeMode(Mode m);
    ComputeMode(unsigned int freq);

    Mode get_mode();
    unsigned int get_frequency();
    std::string get_name();
};

#endif
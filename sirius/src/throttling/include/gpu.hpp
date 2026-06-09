#ifndef HARDWARE_HPP
#define HARDWARE_HPP

// Standard library
#include <vector>

// Project include
#include "extern_nvml.hpp"

class GPU {
  private:
    unsigned int index;
    nvmlDevice_t handle;
  
  public:
    GPU();
    GPU(unsigned int nvml_index);

    unsigned int get_sm_frequency();
    unsigned int get_memory_frequency();
    std::vector<unsigned int> get_supported_graphics_clocks(int mem_frequency);
    std::vector<unsigned int> get_supported_memory_clocks();
    unsigned int get_min_supported_memory_clock();
    unsigned int get_max_supported_memory_clock();
    unsigned int get_min_supported_graphics_clock(int mem_frequency);
    unsigned int get_min_supported_graphics_clock();
    unsigned int get_min_currently_supported_graphics_clock();
    unsigned int get_max_supported_graphics_clock(int mem_frequency);
    unsigned int get_max_supported_graphics_clock();
    unsigned int get_max_currently_supported_graphics_clock();
    std::vector<unsigned int> get_currently_supported_graphics_clock();
    unsigned long long get_total_energy_consumption();
    unsigned int get_curr_pcie_link_generation();
    unsigned int get_curr_pcie_link_width();
    unsigned int get_pcie_speed();

    void set_gpu_locked_clocks(unsigned int min_frequency, unsigned int max_frequency);
    void set_gpu_locked_clocks_force(unsigned int frequency);
    void reset_gpu_locked_clocks();
};

#endif

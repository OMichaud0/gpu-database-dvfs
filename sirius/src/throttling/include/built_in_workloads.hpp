#ifndef BUILT_IN_WORKLOADS_HPP
#define BUILT_IN_WORKLOADS_HPP

// Standard library
#include <string>

// Project includes
#include "workload.hpp"

class BuiltInWorkload {
  private:
    std::string name;
    Workload* workload;

    BuiltInWorkload(std::string name, Workload* workload);
    BuiltInWorkload(BuiltInWorkload const&) = delete;
    ~BuiltInWorkload();
  
  public:
    static BuiltInWorkload& get_memcpy_workload() {
      static BuiltInWorkload w(std::string("MEMCPY"), new MinFrequencyWorkload());
      return w;
    }

    static BuiltInWorkload& get_idle_workload() {
      static BuiltInWorkload w(std::string("IDLE"), new MinFrequencyWorkload());
      return w;
    }

    std::string get_name();
};

#endif
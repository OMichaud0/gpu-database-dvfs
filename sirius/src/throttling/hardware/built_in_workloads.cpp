// Project includes
#include "built_in_workloads.hpp"
#include "scheduler.hpp"

BuiltInWorkload::BuiltInWorkload(std::string name, Workload* workload): name(name), workload(workload) {
  // Automatically register with the default scheduler.
  FrequencyScheduler& s = FrequencyScheduler::get_default();
  // std::cout << "BuiltInWorkload::BuiltInWorkload registering workload: " << name << " " << workload << std::endl;
  s.register_workload(name, workload);
}

BuiltInWorkload::~BuiltInWorkload() {}

std::string BuiltInWorkload::get_name() {
  return name;
}

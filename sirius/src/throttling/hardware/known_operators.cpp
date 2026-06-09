// Project include
#include <known_operators.hpp>

std::map<std::string, std::shared_ptr<ComputeMode>> const KnownOperators::operator_compute_modes = {
  {"CTE+Sink", std::make_shared<ComputeMode>(ComputeMode::MEMORY_BOUND)},
  {"CTE_SCAN+GetData", std::make_shared<ComputeMode>(ComputeMode::MEMORY_BOUND)},
  {"FILTER", std::make_shared<ComputeMode>(ComputeMode::COMPUTE_BOUND)},
  {"HASH_GROUP_BY+GetData", std::make_shared<ComputeMode>(ComputeMode::BALANCED)}, 
  {"HASH_GROUP_BY+Sink", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"HASH_JOIN", std::make_shared<ComputeMode>(ComputeMode::COMPUTE_BOUND)},
  {"HASH_JOIN+GetData", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"HASH_JOIN+Sink", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"NESTED_LOOP_JOIN", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"NESTED_LOOP_JOIN+Sink", std::make_shared<ComputeMode>(ComputeMode::MEMORY_BOUND)},
  {"ORDER_BY+GetData", std::make_shared<ComputeMode>(ComputeMode::MEMORY_BOUND)},
  {"ORDER_BY+Sink", std::make_shared<ComputeMode>(ComputeMode::COMPUTE_BOUND)},
  {"PROJECTION", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"RESULT_COLLECTOR+Sink", std::make_shared<ComputeMode>(ComputeMode::MEMORY_BOUND)},
  {"RIGHT_DELIM_JOIN+Sink", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"TABLE_SCAN+GetData", std::make_shared<ComputeMode>(ComputeMode::COMPUTE_BOUND)},
  {"TABLE_SCAN+GetDataDuckDB", std::make_shared<ComputeMode>(ComputeMode::MEMORY_BOUND)},
  {"TOP_N+GetData", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"TOP_N+Sink", std::make_shared<ComputeMode>(ComputeMode::COMPUTE_BOUND)}, 
  {"UNGROUPED_AGGREGATE+GetData", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
  {"UNGROUPED_AGGREGATE+Sink", std::make_shared<ComputeMode>(ComputeMode::BALANCED)},
};

std::shared_ptr<ComputeMode> KnownOperators::get_operator_compute_mode(std::string operator_name) {
  std::map<std::string, std::shared_ptr<ComputeMode>>::const_iterator it = operator_compute_modes.find(operator_name);
  if (it == operator_compute_modes.end()) {
    std::shared_ptr<ComputeMode> unkown_op = std::make_shared<ComputeMode>(ComputeMode::UNKNOWN);
    return unkown_op;
  }
  std::pair<const std::string, std::shared_ptr<ComputeMode>> value = *it;
  std::shared_ptr<ComputeMode> cm = value.second;
  return cm;
}

ComputeMode::Mode KnownOperators::get_operator_mode(std::string operator_name) {
  std::shared_ptr<ComputeMode> cm = get_operator_compute_mode(operator_name);
  return cm->get_mode();
}

unsigned int KnownOperators::get_operator_frequency(std::string operator_name) {
  std::shared_ptr<ComputeMode> cm = get_operator_compute_mode(operator_name);
  return cm->get_frequency();
}

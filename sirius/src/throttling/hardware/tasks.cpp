// Project include
#include "tasks.hpp"

Task::Task() {
  cudaEventCreateWithFlags(&event, cudaEventDefault);
}

Task::~Task() {
  cudaEventDestroy(event);
}

void Task::record() {
  cudaEventRecord(event);
}

void Task::record_with_stream(cudaStream_t stream) {
  cudaEventRecord(event, stream);
}

void Task::execute(GPU gpu) {
  cudaEventSynchronize(event);
  _execute(gpu);
}

ThrottleTask::ThrottleTask(unsigned int frequency): Task(), frequency(frequency) {}

void ThrottleTask::_execute(GPU gpu) {
  gpu.set_gpu_locked_clocks(0, frequency);
}

ForceThrottleTask::ForceThrottleTask(unsigned int frequency): Task(), frequency(frequency) {}

void ForceThrottleTask::_execute(GPU gpu) {
  gpu.set_gpu_locked_clocks_force(frequency);
}

ResetTask::ResetTask(): Task() {}

void ResetTask::_execute(GPU gpu) {
  gpu.reset_gpu_locked_clocks();
}

ForceResetTask::ForceResetTask(): Task() {}

void ForceResetTask::_execute(GPU gpu) {
  gpu.set_gpu_locked_clocks_force(gpu.get_max_supported_graphics_clock());
}

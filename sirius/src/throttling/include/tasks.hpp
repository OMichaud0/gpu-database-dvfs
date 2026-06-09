#ifndef TASKS_HPP
#define TASKS_HPP

// External libraries
#include <cuda_runtime_api.h>

// Project include
#include "gpu.hpp"

class Task {
  private:
    cudaEvent_t event;
  
  public:
    Task();
    ~Task();

    void record();
    void record_with_stream(cudaStream_t stream);

    virtual void _execute(GPU gpu) = 0;
    void execute(GPU gpu);
};

class ThrottleTask : public Task {
  private:
    unsigned int frequency;
  
  public:
    ThrottleTask(unsigned int frequency);

    void _execute(GPU gpu);

};

class ForceThrottleTask : public Task {
  private:
    unsigned int frequency;
  
  public:
    ForceThrottleTask(unsigned int frequency);

    void _execute(GPU gpu);
};

class ResetTask : public Task {
  public:
    ResetTask();

    void _execute(GPU gpu);

};

class ForceResetTask : public Task {
  public:
    ForceResetTask();

    void _execute(GPU gpu);
};

#endif
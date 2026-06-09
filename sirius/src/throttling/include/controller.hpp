#ifndef CONTROLLER_HPP
#define CONTROLLER_HPP

// Standard library
#include <memory>
#include <string>

// Project include
#include "compute_mode.hpp"
#include "workload.hpp"

class Controller {
  public:
    ~Controller() {};

    virtual void start() = 0;
    virtual void stop() = 0;
};

class NOOPController : public Controller {
  public:
    NOOPController();
    ~NOOPController();

    void start();
    void stop();
};

class ThrottlingController : public Controller {
  private:
    std::string workload_name;
    Workload* workload;
    bool started; // Temporary fix to prevent double start when operators are reused. 
    bool stopped;
  
  public:
    ThrottlingController(std::string name, Workload* w);
    ~ThrottlingController();

    void start();
    void stop();
};

class ComputeModeController : public ThrottlingController {
  private:
    ComputeMode mode;
  
  public:
    ComputeModeController(std::string name, ComputeMode mode);
    ~ComputeModeController();
};

#endif
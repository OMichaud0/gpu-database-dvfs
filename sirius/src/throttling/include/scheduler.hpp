#ifndef SCHEDULER_HPP
#define SCHEDULER_HPP

// Standard library
#include <atomic>
#include <barrier>
#include <condition_variable>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>


// Project include
#include "gpu.hpp"
#include "tasks.hpp"
#include "workload.hpp"

template<class T>
class Node{
  private:
    T* value;
    Node<T>* next;

  public:
    Node();
    Node(T* value);
    Node(T* value, Node<T>* next);

    void set_value(T* v);
    void set_next(Node<T>* n);

    T* get_value();
    Node<T>* get_next();
};

template<class T>
class Queue {
  private:
    std::mutex lock;
    std::condition_variable cv;
    int n_nodes;
    Node<T>* head;
    Node<T>* tail;

  public:
    Queue();
    ~Queue();

    void add(T* v);

    T* get();
    T* get(int ms);
    int size();
};

class SchedulerThread {
  private:
    GPU gpu;
    std::shared_ptr<Queue<Task>> queue;
    int queue_timeout;
    std::atomic_bool* termination_signal;

  public:
    SchedulerThread(GPU gpu, std::shared_ptr<Queue<Task>> queue, int queue_timeout, std::atomic_bool* termination_flag);
    ~SchedulerThread();

  private:
    static void start(std::shared_ptr<Queue<Task>> queue, std::atomic_bool* termination_flag, std::barrier<>& ready);

    Task* get_next_task();
    void execute_task(Task* t);
    void loop();

  public:
    static std::thread construct_and_start(std::shared_ptr<Queue<Task>> queue, std::atomic_bool* termination_flag);

    void run(std::barrier<>& ready);

};

class FrequencyScheduler {
  private:
    unsigned int default_frequency;
    std::shared_ptr<Queue<Task>> queue;
    std::atomic_bool termination_flag;
    std::thread scheduler;
    std::map<std::string, Workload*> workloads;
    std::vector<unsigned int> scheduled_frequencies;

  public:
    static FrequencyScheduler& get_default() {
      // std::cout << "Getting default throttling scheduler" << std::endl;
      static FrequencyScheduler s; // This is technically thread-safe due to magic-statics and the lifetime will extend until the end of the program since it is static.
      // std::cout << "Got static singleton of default throttling scheduler" << std::endl;
      return s;
    }

  public:
    FrequencyScheduler();
    FrequencyScheduler(FrequencyScheduler const&) = delete;
    ~FrequencyScheduler();

  private:
    void create_workload_if_not_exists(std::string workload_name);
    Workload* get_workload(std::string workload_name);
    void schedule_task(Task* task);
    Task* make_throttling_task(unsigned int freq);
    Task* make_reset_task();

  public:
    void operator=(FrequencyScheduler const&)  = delete;
    void stop();
    void register_workload(std::string workload_name);
    void register_workload(std::string workload_name, Workload* workload);
    void schedule_throttling(std::string workload_name, unsigned int frequency = 0);
    void schedule_reset(std::string workload_name, bool force = false);
    // TODO Add in the future if required
    // void schedule_sequential(std::string reset_workload_name, std::string throttling_workload_name, unsigned int frequency);
    unsigned int get_frequency();

};

#endif

// Standard library
#include <iostream>

// Project include
#include "scheduler.hpp"
#include "throttling_config.hpp"

/*
################################################################################
################################################################################
Queue
*/

template <class T> Node<T>::Node(): value(nullptr), next(nullptr) {}

template <class T> Node<T>::Node(T* value): value(value), next(nullptr) {}

template <class T> Node<T>::Node(T* value, Node<T>* next): value(value), next(next) {}

template <class T> void Node<T>::set_value(T* v) {
  value = v;
}

template <class T> void Node<T>::set_next(Node<T>* n) {
  next = n;
}

template <class T> T* Node<T>::get_value() {
  return value;
}

template <class T> Node<T>* Node<T>::get_next() {
  return next;
}

template <class T> Queue<T>::Queue(): n_nodes(0), head(nullptr), tail(nullptr) {}

template <class T> Queue<T>::~Queue() {
  std::lock_guard<std::mutex> guard(lock);
  Node<T>* cur = head;
  while (cur != nullptr) {
    Node<T>* next = cur->get_next();
    delete cur->get_value(); // This can be risky, but as it is currently used, the queue has full ownership of the pointer while the node exists. Maybe move to shared_ptr instead?
    delete cur;
    cur = next;
  }
}

template <class T> void Queue<T>::add(T* v) {
  std::unique_lock<std::mutex> guard(lock, std::defer_lock);
  Node<T>* n = new Node<T>(v);
  guard.lock();
  if (head == nullptr) {
    head = n;
    tail = n;
  } else {
    tail->set_next(n);
    tail = n;
  }
  n_nodes++;
  guard.unlock();
  cv.notify_all();
}

template <class T> T* Queue<T>::get() {
  std::unique_lock<std::mutex> guard(lock);
  Node<T>* n = nullptr;
  do {
    if (head != nullptr) {
      n = head;
    } else {
      cv.wait(guard);
    }
  } while(n == nullptr);
  head = n->get_next();
  if (n == tail) {
    tail = nullptr;
  }
  T* v = n->get_value();
  delete n;
  return v;
}

template <class T> T* Queue<T>::get(int ms) {
  std::chrono::time_point time_limit = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
  std::unique_lock<std::mutex> guard(lock);
  Node<T>* n = nullptr;
  do {
    if (head != nullptr) {
      n = head;
    } else {
      std::cv_status status = cv.wait_until(guard, time_limit);
      if (status == std::cv_status::timeout) {
        return nullptr;
      }
    }
  } while(n == nullptr);
  head = n->get_next();
  if (n == tail) {
    tail = nullptr;
  }
  T* v = n->get_value();
  delete n;
  return v;
}

template <class T> int Queue<T>::size() {
  std::lock_guard<std::mutex> guard(lock);
  return n_nodes;
}

/*
################################################################################
################################################################################
SchedulerThread
*/

SchedulerThread::SchedulerThread(
  GPU gpu,
  std::shared_ptr<Queue<Task>> queue,
  int queue_timeout,
  std::atomic_bool* termination_flag):
  gpu(gpu),
  queue(queue),
  queue_timeout(queue_timeout),
  termination_signal(termination_flag) {}

SchedulerThread::~SchedulerThread() {
  gpu.reset_gpu_locked_clocks();
}

void SchedulerThread::start(
  std::shared_ptr<Queue<Task>> queue,
  std::atomic_bool* termination_flag,
  std::barrier<>& ready) {
  std::cout << "(scheduler thread) Constructing object" << std::endl;
  SchedulerThread s(GPU(), queue, 500, termination_flag);
  std::cout << "(scheduler thread) Constructed object" << std::endl;
  s.run(std::ref(ready));
}

std::thread SchedulerThread::construct_and_start(
  std::shared_ptr<Queue<Task>> queue,
  std::atomic_bool* termination_flag) {
  std::barrier<> ready(2);
  std::cout << "Contructing and starting scheduler thread" << std::endl;
  std::thread t(SchedulerThread::start, queue, termination_flag, std::ref(ready));
  std::cout << "Entering scheduler thread barrier" << std::endl;
  ready.arrive_and_wait();
  std::cout << "Leaving scheduler thread barrier" << std::endl;
  return t;
}

Task* SchedulerThread::get_next_task() {
  return queue->get(queue_timeout);
}

void SchedulerThread::execute_task(Task *t) {
  t->execute(gpu);
}

void SchedulerThread::loop() {
  while (!termination_signal->load()) {
    Task* t = get_next_task();
    if (t != nullptr) {
      execute_task(t);
      delete t;
    }
  }
}

void SchedulerThread::run(std::barrier<>& ready) {
  gpu.reset_gpu_locked_clocks();
  std::cout << "(scheduler thread) Entering ready barrier" << std::endl;
  ready.arrive();
  std::cout << "(scheduler thread) Leaving ready barrier" << std::endl;
  loop();
  std::cout << "(scheduler thread) Leaving loop and shutting down" << std::endl;
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  gpu.reset_gpu_locked_clocks();
}

/*
################################################################################
################################################################################
FrequencyScheduler
*/

FrequencyScheduler::FrequencyScheduler(): termination_flag(false) {
  queue = std::make_shared<Queue<Task>>();
  scheduler = SchedulerThread::construct_and_start(queue, &termination_flag);
  if (ThrottlingConfig::get().default_frequency > 0) {
    schedule_task(make_throttling_task(ThrottlingConfig::get().default_frequency));
    scheduled_frequencies.push_back(ThrottlingConfig::get().default_frequency);
  }
  GPU gpu = GPU();
  default_frequency = gpu.get_max_currently_supported_graphics_clock();
}

FrequencyScheduler::~FrequencyScheduler() {
  std::cout << "destroying throttling scheduler" << std::endl;
  stop();
  for (const auto& [key, value] : workloads) {
    delete value;
  }
}

void FrequencyScheduler::create_workload_if_not_exists(
  std::string workload_name) {
  Workload* w = workloads[workload_name];
  if (w == nullptr) {
    std::cout << "FrequencyScheduler::create_workload_if_not_exists adding missing workload: " << workload_name << std::endl;
    register_workload(workload_name);
  }
}

Workload* FrequencyScheduler::get_workload(std::string workload_name) {
  create_workload_if_not_exists(workload_name);
  Workload* w = workloads[workload_name];
  return w;
}

void FrequencyScheduler::schedule_task(Task *task) {
  task->record();
  queue->add(task);
}

Task* FrequencyScheduler::make_throttling_task(unsigned int freq) {
  if (ThrottlingConfig::get().enable_force_throttling) {
    return new ForceThrottleTask(freq);
  }
  return new ThrottleTask(freq);
}

Task* FrequencyScheduler::make_reset_task() {
  if (ThrottlingConfig::get().enable_force_throttling) {
    return new ForceResetTask();
  }
  return new ResetTask();
}

void FrequencyScheduler::stop() {
  // std::cout << "stopping throttling scheduler thread" << std::endl;
  termination_flag.store(true);
  scheduler.join();
}

void FrequencyScheduler::register_workload(std::string workload_name) {
  LearnedWorkload* w = new LearnedWorkload(workload_name);
  workloads[workload_name] = w;
}

void FrequencyScheduler::register_workload(std::string workload_name, Workload* workload) {
  // std::cout << "FrequencyScheduler::register_workload registering workload: " << workload_name << " " << workload << std::endl;
  std::map<std::string, Workload*>::const_iterator it = workloads.find(workload_name);
  if (it != workloads.end()) {
    delete workloads[workload_name];
  }
  workloads[workload_name] = workload;
}

void FrequencyScheduler::schedule_throttling(std::string workload_name, unsigned int frequency /*= 0*/) {
  // std::cout << "FrequencyScheduler::schedule_throttling number of registered workloads: " << workloads.size() << std::endl;
  if (frequency > 0) {
    Task* t = make_throttling_task(frequency);
    schedule_task(t);
    scheduled_frequencies.push_back(frequency);
    return;
  }
  Workload* w = get_workload(workload_name);
  w->start();
  if (w->is_ready()) {
    Task* t = make_throttling_task(w->get_frequency());
    schedule_task(t);
    scheduled_frequencies.push_back(w->get_frequency());
  }
}

void FrequencyScheduler::schedule_reset(std::string workload_name, bool force /*= false*/) {
  // std::cout << "FrequencyScheduler::schedule_reset entering : " << workload_name << std::endl;
  Workload* w = get_workload(workload_name);
  // std::cout << "FrequencyScheduler::schedule_reset got workload" << std::endl;
  w->stop();
  // std::cout << "FrequencyScheduler::schedule_reset stopped workload" << std::endl;
  if (w->is_ready() || force) {
    if (scheduled_frequencies.size() > 0) {
      scheduled_frequencies.pop_back();
    }
    Task* t;
    if (scheduled_frequencies.size() > 0) {
      t = make_throttling_task(scheduled_frequencies.back());
    } else {
      t = make_reset_task();
    }
    schedule_task(t);
  }
}

unsigned int FrequencyScheduler::get_frequency() {
  if (scheduled_frequencies.size() <= 0) {
    return default_frequency;
  }
  return scheduled_frequencies[scheduled_frequencies.size() - 1];
}

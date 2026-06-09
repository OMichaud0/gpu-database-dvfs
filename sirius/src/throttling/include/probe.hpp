#ifndef PROBE_HPP
#define PROBE_HPP

// Standard library
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// Project include
#include "measurements.hpp"
#include "utils/csv.hpp"

const std::array<std::string, 7> _headers = {
  "id",
  "category",
  "notes",
  "cpu_duration_ms",
  "cuda_duration_ms",
  "gpu_energy_mj",
  "frequency",
};

class ProbeHeader : public CSVHeader {
  public:
    enum Value : uint8_t {
      ID = 0,
      CATEGORY,
      NOTES,
      CPU_DURATION_MS,
      CUDA_DURATION_MS,
      GPU_ENERGY_MJ,
      FREQUENCY,
    };
  
  private:
    Value value;
    static const std::array<std::string, 7> _headers;
  
  private:
    static std::string value_to_string(Value v);
  
  public:
    ProbeHeader() = default;
    ProbeHeader(Value v);

    constexpr operator Value() const {return value;}
    explicit operator bool() const = delete;

    const std::string toString();
};

class ProbeHeaders : public CSVHeaders {
  private:
    static std::vector<std::shared_ptr<CSVHeader>> make_csv_headers();

  public:
    ProbeHeaders();
    ~ProbeHeaders();
};

class ProbeCSVRow : public CSVRow {
  private:
    std::vector<std::shared_ptr<CSVField>> make_csv_fields(
      std::string hashable_id, 
      std::string category, 
      std::string notes, 
      double cpu_duration_ms, 
      float cuda_duration_ms, 
      unsigned long long gpu_energy_mj, 
      unsigned int frequency);

  public:
    ProbeCSVRow(
      std::string hashable_id, 
      std::string category, 
      std::string notes, 
      double cpu_duration_ms, 
      float cuda_duration_ms, 
      unsigned long long gpu_energy_mj, 
      unsigned frequency);
};

class Probe {
  private:
    std::string hashable_id;
    std::string category; // TODO Should probably be a class at some point
    std::string notes;
    CPUTimingMeasurement cpu_measurement;
    CudaTimingMeasurement cuda_measurement;
    GPUEnergyMeasurement gpu_energy_measurement;
    unsigned int frequency;
  
  public:
    Probe(std::string hashable_id, std::string category, std::string notes, unsigned int frequency, cudaStream_t stream = (cudaStream_t)0);
    ~Probe();

    void start();
    void stop();

    std::shared_ptr<ProbeCSVRow> to_csv_row();
};


// TOOD Rename this
class ProbeWriter {
  private:
    static const std::string output_file_name;
    ProbeHeaders headers;
    std::vector<std::shared_ptr<Probe>> probes;
  
  private:
    ProbeWriter();
    ProbeWriter(ProbeWriter const&) = delete;
    ~ProbeWriter();

  private:
    static ProbeWriter& get() {
      static ProbeWriter pw; 
      return pw;
    }

    std::shared_ptr<Probe> addProbe(std::string hashable_id, std::string category, std::string notes, unsigned int frequency);

  public:
    static std::shared_ptr<Probe> newProbe(std::string hashable_id, std::string category, std::string notes, unsigned int frequency);
};

#endif
// Standard library
#include <iostream>

// Project include
#include "probe.hpp"

std::array<std::string, 7> const ProbeHeader::_headers = {
  "id",
  "category",
  "notes",
  "cpu_duration_ms",
  "cuda_duration_ms",
  "gpu_energy_mj",
  "frequency"
};

std::string const ProbeWriter::output_file_name = "probes.csv";

ProbeHeader::ProbeHeader(Value v): CSVHeader(value_to_string(v)) {}

std::string ProbeHeader::value_to_string(Value v) {
  return _headers[v];
}

const std::string ProbeHeader::toString() {
  return value_to_string(value);
}

std::vector<std::shared_ptr<CSVHeader>> ProbeHeaders::make_csv_headers() {
  std::vector<std::shared_ptr<CSVHeader>> headers;
  headers.push_back(std::make_shared<ProbeHeader>(ProbeHeader::ID));
  headers.push_back(std::make_shared<ProbeHeader>(ProbeHeader::CATEGORY));
  headers.push_back(std::make_shared<ProbeHeader>(ProbeHeader::NOTES));
  headers.push_back(std::make_shared<ProbeHeader>(ProbeHeader::CPU_DURATION_MS));
  headers.push_back(std::make_shared<ProbeHeader>(ProbeHeader::CUDA_DURATION_MS));
  headers.push_back(std::make_shared<ProbeHeader>(ProbeHeader::GPU_ENERGY_MJ));
  headers.push_back(std::make_shared<ProbeHeader>(ProbeHeader::FREQUENCY));
  return headers;
}

ProbeHeaders::ProbeHeaders(): CSVHeaders(make_csv_headers()) {}

ProbeHeaders::~ProbeHeaders() {}

std::vector<std::shared_ptr<CSVField>> ProbeCSVRow::make_csv_fields(
    std::string hashable_id, 
    std::string category, 
    std::string notes, 
    double cpu_duration_ms, 
    float cuda_duration_ms, 
    unsigned long long gpu_energy_mj,
    unsigned int frequency
  ) {
  std::vector<std::shared_ptr<CSVField>> fields;
  fields.push_back(std::make_shared<SizeField>(std::hash<std::string>{}(hashable_id)));
  fields.push_back(std::make_shared<StringField>(category));
  fields.push_back(std::make_shared<StringField>(notes));
  fields.push_back(std::make_shared<DoubleField>(cpu_duration_ms));
  fields.push_back(std::make_shared<FloatField>(cuda_duration_ms));
  fields.push_back(std::make_shared<UnsignedLongLongField>(gpu_energy_mj));
  fields.push_back(std::make_shared<UnsignedIntField>(frequency));
  return fields;
}

ProbeCSVRow::ProbeCSVRow(
  std::string hashable_id, 
  std::string category, 
  std::string notes, 
  double cpu_duration_ms, 
  float cuda_duration_ms, 
  unsigned long long gpu_energy_mj, 
  unsigned int frequency): CSVRow(make_csv_fields(hashable_id, category, notes, cpu_duration_ms, cuda_duration_ms, gpu_energy_mj, frequency)) {}

Probe::Probe(
  std::string hashable_id, 
  std::string category, 
  std::string notes, 
  unsigned int frequency,
  cudaStream_t stream /*= (cudaStream_t)0*/): hashable_id(hashable_id), category(category), notes(notes), frequency(frequency), cuda_measurement(stream) {}

Probe::~Probe() {
  std::cout << "Probe::~Probe Destructor called " << category << std::endl;
}

void Probe::start() {
  cpu_measurement.start();
  cuda_measurement.start();
  gpu_energy_measurement.start();
}

void Probe::stop() {
  cuda_measurement.stop();
  cpu_measurement.stop();
  gpu_energy_measurement.stop();
}

std::shared_ptr<ProbeCSVRow> Probe::to_csv_row() {
  return std::make_shared<ProbeCSVRow>(hashable_id, category, notes, cpu_measurement.get(), cuda_measurement.get(), gpu_energy_measurement.get(), frequency);
}

ProbeWriter::ProbeWriter() {}

ProbeWriter::~ProbeWriter() {
  std::vector<std::shared_ptr<CSVRow>> rows;
  for (std::vector<std::shared_ptr<Probe>>::iterator iter = std::begin(probes); iter != std::end(probes); iter++) {
    rows.push_back((*iter)->to_csv_row());
  }
  CSV csv(headers, rows);
  csv.write(output_file_name);
}

std::shared_ptr<Probe> ProbeWriter::addProbe(std::string hashable_id, std::string category, std::string notes, unsigned int frequency) {
  std::shared_ptr<Probe> p = std::make_shared<Probe>(hashable_id, category, notes, frequency);
  probes.push_back(p);
  return p;
}

std::shared_ptr<Probe> ProbeWriter::newProbe(std::string hashable_id, std::string category, std::string notes, unsigned int frequency) {
  return get().addProbe(hashable_id, category, notes, frequency);
}

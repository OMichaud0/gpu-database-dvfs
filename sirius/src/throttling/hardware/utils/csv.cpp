// Standard library
#include <fstream>
#include <iomanip>
#include <ios>
#include <iostream>

// Project include
#include "utils/csv.hpp"

template <class T> BasicTypeField<T>::BasicTypeField(T v): value(v) {}

template <class T> void BasicTypeField<T>::write(std::ostream& out) {
  out << value;
}

IntField::IntField(int x): BasicTypeField(x) {}

UnsignedIntField::UnsignedIntField(unsigned int x): BasicTypeField(x) {}

UnsignedLongLongField::UnsignedLongLongField(unsigned long long x): BasicTypeField(x) {}

SizeField::SizeField(size_t s): BasicTypeField(s) {}

FloatField::FloatField(float x, int precision /* = 2 */): BasicTypeField(x), precision(precision) {}

void FloatField::write(std::ostream& out) {
  const int default_precision{out.precision()};
  out << std::fixed << std::setprecision(precision) << value;
  out << std::defaultfloat << std::setprecision(default_precision);
}

DoubleField::DoubleField(double x, int precision /* = 2 */): BasicTypeField(x), precision(precision) {}

void DoubleField::write(std::ostream& out) {
  const int default_precision{out.precision()};
  out << std::fixed << std::setprecision(precision) << value;
  out << std::defaultfloat << std::setprecision(default_precision);
}

StringField::StringField(std::string s): BasicTypeField(s) {}

CSVHeader::CSVHeader(std::string name): StringField(name) {}

CSVRow::CSVRow(std::vector<std::shared_ptr<CSVField>> fields): fields(fields) {}

int CSVRow::get_width() {
  return fields.size();
}

void CSVRow::write(std::ostream& out) {
  bool append_separator = false;
  for (std::vector<std::shared_ptr<CSVField>>::iterator iter = std::begin(fields); iter != std::end(fields); iter++) {
    if (append_separator) {
      out << ",";
    }
    (*iter)->write(out);
    append_separator = true;
  }
}

std::vector<std::shared_ptr<CSVField>> CSVHeaders::convert_to_fields(std::vector<std::shared_ptr<CSVHeader>> headers) {
  std::vector<std::shared_ptr<CSVField>> fields;
  for (std::vector<std::shared_ptr<CSVHeader>>::iterator iter = std::begin(headers); iter != std::end(headers); iter++) {
    fields.push_back(*iter);
  }
  return fields;
}

CSVHeaders::CSVHeaders(std::vector<std::shared_ptr<CSVHeader>> headers): CSVRow(convert_to_fields(headers)) {}

CSV::CSV(CSVHeaders headers, std::vector<std::shared_ptr<CSVRow>> rows): headers(headers), rows(rows) {}

void CSV::write(std::string filename) {
  std::ofstream out(filename);
  int width = headers.get_width();
  headers.write(out);
  out << std::endl;
  for (std::vector<std::shared_ptr<CSVRow>>::iterator iter = std::begin(rows); iter != std::end(rows); iter++) {
    std::shared_ptr<CSVRow> row = *iter;
    if (row->get_width() != width) {
      // TODO Error management
      std::cout << "CSV::write found row with wrong width: expected(" << width << ") actual(" << row->get_width() << ")" << std::endl;
    }
    row->write(out);
    out << std::endl;
  }
}

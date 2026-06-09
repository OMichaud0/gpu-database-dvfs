#ifndef UTILS_CSV_HPP
#define UTILS_CSV_HPP

// Standard library
#include <cstddef>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

class CSVField {
  public:
    virtual void write(std::ostream& out) = 0;
};

template <class T>
class BasicTypeField : public CSVField {
  protected:
    T value;
  
  public:
    BasicTypeField(T v);

    void write(std::ostream& out);

};

class IntField : public BasicTypeField<int> {
  public:
    IntField(int x);
};

class UnsignedIntField : public BasicTypeField<unsigned int> {
  public:
    UnsignedIntField(unsigned int x);
};

class UnsignedLongLongField : public BasicTypeField<unsigned long long> {
  public:
    UnsignedLongLongField(unsigned long long x);
};

class SizeField : public BasicTypeField<size_t> {
  public:
    SizeField(size_t s);
};

class FloatField : public BasicTypeField<float> {
  private:
    int precision;
  public:
    FloatField(float x, int precision = 2);

    void write(std::ostream& out);
};

class DoubleField : public BasicTypeField<double> {
  private:
    int precision;
  public:
    DoubleField(double x, int precision = 2);

    void write(std::ostream& out);
};

class StringField : public BasicTypeField<std::string> {
  public:
    StringField(std::string s);
};

class CSVHeader : public StringField {
  public:
    CSVHeader() = default;
    CSVHeader(std::string name);
};

class CSVRow {
  private:
    std::vector<std::shared_ptr<CSVField>> fields;

  public:
    CSVRow(std::vector<std::shared_ptr<CSVField>> fields);

    int get_width();

    void write(std::ostream& out);
};

class CSVHeaders : public CSVRow {
  private:
    static std::vector<std::shared_ptr<CSVField>> convert_to_fields(std::vector<std::shared_ptr<CSVHeader>> headers);

  public:
    CSVHeaders(std::vector<std::shared_ptr<CSVHeader>> headers);
};

class CSV {
  private:
    CSVHeaders headers;
    std::vector<std::shared_ptr<CSVRow>> rows;

  public:
    CSV(CSVHeaders headers, std::vector<std::shared_ptr<CSVRow>> rows);

    void write(std::string filename);
};

#endif
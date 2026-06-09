#ifndef RANGE_SEARCH_HPP
#define RANGE_SEARCH_HPP

// Standard library
#include <vector>

class RangeSearch {
  public:
    virtual ~RangeSearch() {};

    virtual void reset() = 0;
    virtual void move_left() = 0;
    virtual void move_right() = 0;

    virtual bool is_done() = 0;
    virtual int get_min() = 0;
    virtual int get_max() = 0;
    virtual int get_index() = 0;
};

class PseudoBinarySearch : public RangeSearch {
  private:
    int original_min;
    int original_max;
    int cur_min;
    int cur_max;
    int cur_index;
    double reduction_coefficient;

    void compute_index();
    void update(int min, int max);
    int compute_offset();

  public:
    PseudoBinarySearch(int min, int max, double coefficient = 0.5);

    void reset();
    void move_left();
    void move_right();

    bool is_done();
    int get_min();
    int get_max();
    int get_index();
};

class PointUpdateSearch : public RangeSearch {
  private:
    int original_index;
    int min;
    int max;
    int index;
  
  public:
    PointUpdateSearch(int min, int max, int index);

    void reset();
    void move_left();
    void move_right();

    bool is_done();
    int get_min();
    int get_max();
    int get_index();
};

// TODO This should go in a util package
template<class T>
class CircularArray {
  private:
    std::vector<T> internal_array;
    int cur_index;
    int cur_length;
  
  public:
    CircularArray();
    CircularArray(int size);

    void reset();
    void update(T value);

    bool is_full();
    int size();

    const T& operator[](int index) const;
};

class StabilizedPointUpdateSearch : public RangeSearch {
  private:
    int original_index;
    int min;
    int max;
    int index;
    bool keep_high;
    CircularArray<int> history;
    bool stabilized;

    bool check_stabilized();
  
  public:
    StabilizedPointUpdateSearch(int min, int max, int index, int history_size = 10, bool keep_high = true);

    void reset();
    void move_left();
    void move_right();

    bool is_done();
    int get_min();
    int get_max();
    int get_index();
};

#endif
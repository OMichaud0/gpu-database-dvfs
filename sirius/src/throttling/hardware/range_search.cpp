// Standard library
#include <algorithm>
#include <iostream>

// Project include
#include "range_search.hpp"

/*
################################################################################
################################################################################
PseudoBinarySearch
*/

PseudoBinarySearch::PseudoBinarySearch(int min, int max, double coefficient /*= 0.5*/): 
  original_min(min), 
  original_max(max), 
  reduction_coefficient(coefficient) {
  reset();
}

void PseudoBinarySearch::compute_index() {
  cur_index = (cur_min + cur_max) / 2;
}

void PseudoBinarySearch::update(int min, int max) {
  if (min >= max) {
    // TODO Error management
    std::cout << "PseudoBinarySearch impossible update with min(" << min << ") >= max(" << max << ")" << std::endl;
  }
  cur_min = min;
  cur_max = max;
  compute_index();
}

int PseudoBinarySearch::compute_offset() {
  int delta = cur_max - cur_min;
  int offset = delta * reduction_coefficient;
  if (offset <= 0) {
    offset = 1;
  }
  return offset;
}

void PseudoBinarySearch::reset() {
  cur_min = original_min;
  cur_max = original_max;
  compute_index();
}

void PseudoBinarySearch::move_left() {
  if (is_done()) {
    return;
  }
  int offset = compute_offset();
  update(cur_min, cur_min + offset);
}

void PseudoBinarySearch::move_right() {
  if (is_done()) {
    return;
  }
  int offset = compute_offset();
  update(cur_max - offset, cur_max);
}

bool PseudoBinarySearch::is_done() {
  return false;
}

int PseudoBinarySearch::get_min() {
  return cur_min;
}

int PseudoBinarySearch::get_max() {
  return cur_max;
}

int PseudoBinarySearch::get_index() {
  return cur_index;
}

/*
################################################################################
################################################################################
PointUpdateSearch
*/

PointUpdateSearch::PointUpdateSearch(int min, int max, int index): min(min), max(max), original_index(index) {
  if (!(0 <= min && min <= index && index < max)) {
    // TODO Error management
    std::cout << "PointUpdateSearch constructor invalid inputs: " << min << " " << max << " " << index << std::endl; 
  }
  reset();
}

void PointUpdateSearch::reset() {
  index = original_index;
}

void PointUpdateSearch::move_left() {
  if (min < index) {
    index--;
  }
}

void PointUpdateSearch::move_right() {
  if (index + 1 < max) {
    index++;
  }
}

bool PointUpdateSearch::is_done() {
  return false;
}

int PointUpdateSearch::get_min() {
  return min;
}

int PointUpdateSearch::get_max() {
  return max;
}

int PointUpdateSearch::get_index() {
  return index;
}

/*
################################################################################
################################################################################
StabilizedPointUpdateSearch
*/

template <class T> CircularArray<T>::CircularArray() {
  internal_array.resize(10);
  reset();
}

template <class T> CircularArray<T>::CircularArray(int size) {
  internal_array.resize(size);
  reset();
}

template <class T> void CircularArray<T>::reset() {
  cur_index = 0;
  cur_length = 0;
}

template <class T> void CircularArray<T>::update(T value) {
  internal_array[cur_index] = value;
  cur_index = (++cur_index) % internal_array.size();
  cur_length = std::min(cur_length + 1, internal_array.size());
}

template <class T> bool CircularArray<T>::is_full() {
  return cur_length == internal_array.size();
}

template <class T> int CircularArray<T>::size() {
  return internal_array.size();
}

template <class T> const T &CircularArray<T>::operator[](int index) const {
  int i = index % internal_array.size();
  return internal_array[i];
}

StabilizedPointUpdateSearch::StabilizedPointUpdateSearch(int min, int max,
                                                         int index,
                                                         int history_size /*= 10*/,
                                                         bool keep_high /*= true*/):
  min(min), 
  max(max),
  original_index(index),
  history(history_size),
  keep_high(keep_high) {
  reset();
}

bool StabilizedPointUpdateSearch::check_stabilized() {
  if (stabilized) {
    return true;
  } else if (!history.is_full()) {
    return false;
  }
  int prev_prev = -1;
  int prev = -1;
  for (int i = 0; i <= history.size(); i++) {
    int x = history[i];
    prev_prev = prev;
    prev = x;
    if (prev_prev >= 0 && prev_prev != x) {
      return false;
    }
  }
  stabilized = true;
  if (keep_high) {
    index = std::max(prev_prev, prev);
  } else {
    index = std::min(prev_prev, prev);
  }
  return true;
}

void StabilizedPointUpdateSearch::reset() {
  index = original_index;
  history.reset();
}

void StabilizedPointUpdateSearch::move_left() {
  if (check_stabilized()) {
    return;
  } else if (min < index) {
    index--;
  }
}

void StabilizedPointUpdateSearch::move_right() {
  if (check_stabilized()) {
    return;
  } else if (index + 1 < max) {
    index++;
  }
}

bool StabilizedPointUpdateSearch::is_done() {
  return false;
}

int StabilizedPointUpdateSearch::get_min() {
  return min;
}

int StabilizedPointUpdateSearch::get_max() {
  return max;
}

int StabilizedPointUpdateSearch::get_index() {
  return index;
}

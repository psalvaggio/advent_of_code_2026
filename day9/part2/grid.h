#pragma once

#include <memory>

template <typename T> class Grid {
public:
  constexpr Grid(int h, int w, T overflow_val)
      : data_(new T[h * w]), h_(h), w_(w), n_(h * w),
        overflow_val_(overflow_val) {}

  constexpr Grid(const Grid &other)
      : data_(new T[other.n_]), h_(other.h_), w_(other.w_), n_(other.n_),
        overflow_val_(other.overflow_val_) {
    for (int i = 0; i < n_; i++)
      data_[i] = other.data_[i];
  }

  constexpr Grid<T> &operator=(Grid<T> &&) = default;

  constexpr Grid(Grid &&other) = default;

  constexpr T &operator()(int r, int c) {
    if (r < 0 || c < 0 || r >= h_ || c >= w_)
      return overflow_val_;
    return data_[r * w_ + c];
  }
  constexpr T operator()(int r, int c) const {
    if (r < 0 || c < 0 || r >= h_ || c >= w_)
      return overflow_val_;
    return data_[r * w_ + c];
  }

  constexpr int w() const { return w_; }
  constexpr int h() const { return h_; }

  constexpr void fill(T v) {
    int n = w_ * h_;
    for (int i = 0; i < n; i++)
      data_[i] = v;
  }

private:
  std::unique_ptr<T[]> data_;
  int h_;
  int w_;
  int n_;
  T overflow_val_;
};

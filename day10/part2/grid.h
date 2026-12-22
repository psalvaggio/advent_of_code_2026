#pragma once

#include <memory>
#include <utility>

template <typename T> class Grid {
public:
  constexpr Grid(int h, int w) : data_(new T[h * w]), h_(h), w_(w), n_(h * w) {}
  constexpr Grid(std::unique_ptr<T[]> data, int h, int w)
      : data_(std::move(data)), h_(h), w_(w), n_(h * w) {}

  constexpr Grid(const Grid &other)
      : data_(new T[other.n_]), h_(other.h_), w_(other.w_), n_(other.n_) {
    for (int i = 0; i < n_; i++)
      data_[i] = other.data_[i];
  }

  constexpr Grid<T> &operator=(Grid<T> &&) = default;

  constexpr Grid(Grid &&other) = default;

  constexpr T &operator()(int r, int c) { return data_[r * w_ + c]; }
  constexpr T operator()(int r, int c) const { return data_[r * w_ + c]; }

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
};

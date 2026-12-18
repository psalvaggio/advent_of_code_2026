#pragma once

#include <flat_map>
#include <memory>
#include <utility>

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

  constexpr void set(int r, int c, T val) {
    if (tracking_changes_) {
      auto x = std::make_pair(r, c);
      if (!rollback_.contains(x)) {
        rollback_[x] = (*this)(r, c);
      }
    }
    data_[r * w_ + c] = val;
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

  constexpr void trackChanges() {
    tracking_changes_ = true;
    rollback_.clear();
  }

  constexpr bool trackingChanges() const { return trackingChanges; }

  constexpr void commit() {
    tracking_changes_ = false;
    rollback_.clear();
  }

  constexpr void rollback() {
    tracking_changes_ = false;
    for (const auto &[loc, val] : rollback_) {
      data_[loc.first * w_ + loc.second] = val;
    }
    rollback_.clear();
  }

private:
  std::unique_ptr<T[]> data_;
  int h_;
  int w_;
  int n_;
  T overflow_val_;
  bool tracking_changes_ = false;
  std::flat_map<std::pair<int, int>, T> rollback_;
};

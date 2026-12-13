#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "int_to_string.h"

template <typename T> class Matrix {
public:
  constexpr Matrix(size_t r, size_t c, T fill = 0)
      : m_(r * c, fill), r_(r), c_(c) {}

  constexpr Matrix(Matrix &&m) = default;

  template <typename U>
  constexpr Matrix(const Matrix<U> &m)
      : m_(m.rows() * m.cols()), r_(m.rows()), c_(m.cols()) {
    for (size_t r = 0; r < r_; r++) {
      for (size_t c = 0; c < c_; c++) {
        (*this)(r, c) = static_cast<T>(m(r, c));
      }
    }
  }

  constexpr size_t rows() const { return r_; }
  constexpr size_t cols() const { return c_; }

  constexpr T &operator()(size_t r, size_t c) { return m_[r * c_ + c]; }
  constexpr T operator()(size_t r, size_t c) const { return m_[r * c_ + c]; }

  constexpr void swapRows(size_t r0, size_t r1) {
    for (size_t c = 0; c < c_; c++)
      std::swap((*this)(r0, c), (*this)(r1, c));
  }

  // Gauss-Jordan elimination inverse
  constexpr Matrix<double> gj_inv() const {
    Matrix<double> m(*this);
    Matrix<double> inv(r_, c_, 0);
    for (size_t r = 0; r < r_; r++)
      inv(r, r) = 1;

    // Work our way down and to the right on the diagonal
    size_t pivot_row = 0;
    for (size_t pivot_col = 0; pivot_col < c_ && pivot_row < r_; pivot_col++) {
      // Find a row that has a non-zero pivot element
      size_t rp = r_;
      for (size_t r = pivot_row; r < r_; r++) {
        if (auto v = m(r, pivot_col); v > 1e-10 || v < -1e-10) {
          rp = r;
          break;
        }
      }
      if (rp == r_)
        continue;

      // Swap it to the pivot row
      if (rp != pivot_row) {
        m.swapRows(pivot_row, rp);
        inv.swapRows(pivot_row, rp);
      }

      // Normalize the pivot row to have a 1 in the pivot column
      if (auto piv = m(pivot_row, pivot_col); piv != 1) {
        double norm = 1 / piv;
        for (size_t c = 0; c < c_; c++) {
          m(pivot_row, c) *= norm;
          inv(pivot_row, c) *= norm;
        }
      }

      // Clear the column
      for (size_t r = 0; r < r_; r++) {
        if (r == pivot_row || m(r, pivot_col) == 0)
          continue;

        double factor = m(r, pivot_col);
        for (size_t c = 0; c < c_; c++) {
          m(r, c) -= factor * m(pivot_row, c);
          inv(r, c) -= factor * inv(pivot_row, c);
        }
        m(r, pivot_col) = 0; // Eliminate any rounding error
      }

      pivot_row++;
    }

    // Our matrices are singular, so zero out any rows we weren't able to solve
    for (auto r = pivot_row; r < r_; r++) {
      for (auto c = 0; c < c_; c++) {
        inv(r, c) = 0;
      }
    }

    return inv;
  }

  template <typename U>
  constexpr Matrix<std::invoke_result_t<std::multiplies<>, T, U>>
  mul(const Matrix<U> &m) {
    using ResT = std::invoke_result_t<std::multiplies<>, T, U>;
    if (c_ != m.rows())
      throw std::runtime_error("invalid matrix dims for mul");

    auto nc = m.cols();
    Matrix<std::invoke_result_t<std::multiplies<>, T, U>> res(r_, nc);
    for (size_t r = 0; r < r_; r++) {
      for (size_t c = 0; c < nc; c++) {
        ResT x = 0;
        for (size_t i = 0; i < c_; i++) {
          x += (*this)(r, i) * m(i, c);
        }
        res(r, c) = x;
      }
    }
    return res;
  }

  constexpr std::string to_string(int decimal_places = 0) const {
    std::string res;
    int scale = 1;
    for (int i = 0; i < decimal_places; i++)
      scale *= 10;
    for (size_t r = 0; r < r_; r++) {
      for (size_t c = 0; c < c_; c++) {
        auto val = (*this)(r, c);
        if constexpr (std::is_floating_point_v<T>) {
          res += val >= 0 ? " " : "";
          auto int_part = static_cast<int64_t>(val);
          auto frac_part =
              static_cast<int64_t>((val - static_cast<int64_t>(val)) * scale);
          if (val < 0)
            frac_part *= -1;
          res += int_to_string(int_part) + "." + int_to_string(frac_part) + " ";
        } else {
          res += val >= 0 ? " " : "";
          res += int_to_string(val) + " ";
        }
      }
      res += "\n";
    }
    return res;
  }

private:
  std::vector<T> m_;
  size_t r_;
  size_t c_;
};

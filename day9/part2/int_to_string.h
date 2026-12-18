#pragma once

#include <charconv>
#include <limits>
#include <string>

template <typename T> constexpr std::string int_to_string(T v) {
  constexpr size_t bufsize = std::numeric_limits<T>::digits10 + 2;
  char buf[bufsize]{};
  const auto res = std::to_chars(buf, buf + bufsize, v);
  return std::string(buf, res.ptr);
}

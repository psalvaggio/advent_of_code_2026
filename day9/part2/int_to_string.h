#pragma once

#include <charconv>
#include <limits>
#include <string>

constexpr std::string int_to_string(int v) {
  constexpr size_t bufsize = std::numeric_limits<int>::digits10 + 2;
  char buf[bufsize]{};
  const auto res = std::to_chars(buf, buf + bufsize, v);
  return std::string(buf, res.ptr);
}

#include <algorithm>
#include <fstream>
#include <iostream>
#include <numeric>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>

constexpr bool test(std::string_view barcode, std::string_view candidate) {
  auto len = barcode.size();
  auto candidate_len = candidate.size();

  for (std::size_t i = 0; i < len; i++) {
    char actual = barcode[i];
    if (actual == '?')
      continue;
    char predicted = candidate[i % candidate_len];
    if (actual != predicted)
      return false;
  }
  return true;
}

// static_assert(test("rgbrgbrgbr", "rgb"));
// static_assert(test("?rv", "vr"));
// static_assert(!test("?rv", "rv"));

constexpr bool viable(std::string_view barcode, std::string_view candidate) {
  auto len = barcode.size();
  auto candidate_len = candidate.size();

  for (std::size_t i = 0; i < len; i++) {
    char actual = barcode[i];
    if (actual == '?')
      continue;
    char predicted = candidate[i % candidate_len];
    if (predicted == '?')
      continue;
    if (actual != predicted)
      return false;
  }
  return true;
}

// static_assert(test("rgbrgbrgbr", "rgb"));

constexpr std::string_view kOptions = "roygbv";

constexpr bool tryHelper(std::string_view barcode, std::string_view candidate,
                         size_t wildcard_idx) {
  if (!viable(barcode, candidate))
    return false;

  size_t next_wildcard = 0;
  for (size_t i = wildcard_idx + 1; i < candidate.size(); i++) {
    if (candidate[i] == '?') {
      next_wildcard = i;
      break;
    }
  }

  std::string current(candidate);
  for (char c : kOptions) {
    current[wildcard_idx] = c;
    if (next_wildcard == 0) {
      if (test(barcode, current))
        return true;
    } else {
      if (viable(barcode, current)) {
        if (tryHelper(barcode, current, next_wildcard))
          return true;
      }
    }
  }

  return false;
}

constexpr bool tryPatternsOfLength(std::string_view barcode, int length) {
  // Seed with static stuff
  std::string candidate(length, '?');
  int n_wildcards = 0;
  size_t first_wildcard = length;
  for (size_t i = 0; i < length; i++) {
    if (barcode[i] != '?') {
      candidate[i] = barcode[i];
    } else {
      if (first_wildcard == length) {
        first_wildcard = i;
      }
      n_wildcards++;
    }
  }

  if (n_wildcards == 0)
    return test(barcode, candidate);

  return tryHelper(barcode, candidate, first_wildcard);
}

constexpr int computeLine(std::string_view line) {
  if (std::all_of(line.begin(), line.end(), [](char c) { return c == '?'; }))
    return 1;

  for (size_t i = 1; i < line.size(); i++) {
    if (tryPatternsOfLength(line, i))
      return i;
  }

  return line.size();
}

// static_assert(computeLine("rgbrgbrgbr") == 3);
// static_assert(computeLine("?rv") == 2);
// static_assert(computeLine("o??v???y") == 5);
// static_assert(computeLine("??bg?v??") == 4);
// static_assert(computeLine("??b?????") == 1);
// static_assert(computeLine("???") == 1);

constexpr int getAnswer(const std::string_view input_data) {

  int res = 0;
  for (auto line_subrange : std::views::split(input_data, '\n')) {
    auto line = std::string_view{std::ranges::begin(line_subrange),
                                 std::ranges::end(line_subrange)};
    if (line.size() == 0)
      continue;
    res += computeLine(line);
  }

  return res;
}

// static_assert(getAnswer("rgbrgbrgbr\n?rv\no??v???y\n??bg?v??\n??b?????\n???")
// == 16);

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

constexpr int answer = getAnswer(input_data);
static_assert(answer == 0);

/*
int getAnswerRuntime() {
  std::ifstream file("input.txt");
  if (!file.is_open()) {
    throw std::runtime_error("Could not open file");
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();
  auto contents = buffer.str();
  return getAnswer(contents);
}

int main() {
  int answer = getAnswerRuntime();
  std::cout << answer << std::endl;
  return 0;
}
*/

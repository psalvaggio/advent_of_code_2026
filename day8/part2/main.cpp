#include <algorithm>
#include <charconv>
#include <cstring>
#include <flat_map>
#include <flat_set>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// abcde

// abcdea
// ^
// a

// abcdeacb
//  ^^
// cb

// abcdeacbedc
//   ^^^
// edc

// abcdeacbedccaed
//    ^^^^
// caed

// abcdeacbedccaedebcae
// ebcae

// abcdeacbedccaedebcaecdebca
// cdebca

// abcdeacbedccaedebcaecdebcaaccdebc
// accdebc

// abcdeacbedccaedebcaecdebcaaccdebcdeaccdeb
// deaccdeb

// abcdeacbedccaedebcaecdebcaaccdebcdeaccdebbedeaccde
// bedeaccde

// abcdeacbedccaedebcaecdebcaaccdebcdeaccdebbedeaccdeacbedeaccd
// acbedeaccd

// abcdeacbedccaedebcaecdebcaaccdebcdeaccdebbedeaccdeacbedeaccdceacbedeacc
// ceacbedeacc

template <std::integral T> constexpr std::string constexpr_to_string(T value) {
  // +1 for potential minus sign, +1 because digits10 is floor(log10(max))
  constexpr std::size_t buf_size = std::numeric_limits<T>::digits10 + 2;
  char buf[buf_size]{};

  auto [ptr, ec] = std::to_chars(buf, buf + buf_size, value);
  return std::string(buf, ptr);
}

constexpr std::pair<int, int> getSegment(std::uint64_t seed_length,
                                         std::uint64_t idx) {
  if (idx < seed_length)
    return {0, idx};
  idx -= seed_length;

  std::uint64_t n = 1;
  do {
    if (idx < n) {
      return {n, idx};
    }
    idx -= n;
    n++;
  } while (true);
}

/*
static_assert(getSegment(5, 0).first == 0);
static_assert(getSegment(5, 0).second == 0);
static_assert(getSegment(5, 4).first == 0);
static_assert(getSegment(5, 4).second == 4);
static_assert(getSegment(5, 5).first == 1);
static_assert(getSegment(5, 5).second == 0);
static_assert(getSegment(5, 6).first == 2);
static_assert(getSegment(5, 6).second == 0);
static_assert(getSegment(5, 7).first == 2);
static_assert(getSegment(5, 7).second == 1);
static_assert(getSegment(5, 8).first == 3);
static_assert(getSegment(5, 8).second == 0);
static_assert(getSegment(5, 10).first == 3);
static_assert(getSegment(5, 10).second == 2);
static_assert(getSegment(5, 11).first == 4);
static_assert(getSegment(5, 11).second == 0);
static_assert(false);
*/

constexpr std::string getAnswer(std::string_view seed, std::uint64_t start,
                                int length) {
  auto first_src = getSegment(seed.size(), start);
  std::vector<std::pair<int, int>> sources{first_src};
  std::flat_set<int> distinct_step_nums{first_src.first};
  for (std::uint64_t i = 1; i < length; i++) {
    auto [last_step, last_idx] = sources.back();
    auto idx = last_idx + 1;
    if (idx == last_step) {
      idx = 0;
      last_step++;
      distinct_step_nums.insert(last_step);
    }
    sources.emplace_back(last_step, idx);
  }
  auto max_step_num = sources.back().first;

  std::uint64_t needed = max_step_num - 1 + max_step_num;

  std::unique_ptr<char[]> buf(new char[needed * 2]);
  std::size_t buf_size = seed.size();
  for (int i = 0; i < buf_size; i++) {
    buf[i] = seed[i];
  }

  int n = 1;
  while (buf_size < needed) {
    int start = n - 1;
    for (int i = 0; i < n; i++) {
      buf[buf_size++] = buf[start + n - i - 1];
    }
    n++;
  }

  std::flat_map<int, std::string> steps;
  for (auto step_num : distinct_step_nums) {
    std::string_view extract =
        std::string_view(buf.get() + step_num - 1, step_num);
    steps[step_num] = std::string(extract.rbegin(), extract.rend());
  }

  std::string answer;
  for (const auto [step, idx] : sources) {
    answer += steps.at(step)[idx];
  }

  return answer;
}

// constexpr std::string_view seed = "abcde";
// constexpr int start = 60;
// constexpr int length = 8;

constexpr std::string_view seed = "krdhjtcf";
constexpr std::uint64_t start = 1589 + 100000000000000;
constexpr int length = 16;

static_assert(false, getAnswer(seed, start - 1, length));

#include <charconv>
#include <flat_map>
#include <format>
#include <numeric>
#include <ranges>
#include <string>
#include <vector>

constexpr int getAnswer() {
  constexpr char data[] = {
#embed "input.txt"
  };
  std::string_view input_data{data, sizeof(data)};

  std::flat_map<int, int> map;
  for (auto word : std::views::split(input_data, '\n')) {
    auto line =
        std::string_view{std::ranges::begin(word), std::ranges::end(word)};
    int value = -1;
    std::from_chars(word.data(), word.data() + word.size(), value);
    if (value == -1)
      continue;
    if (auto it = map.find(value); it != map.end()) {
      it->second++;
    } else {
      map[value] = 1;
    }
  }

  std::array<std::array<int, 2>, 3> most_common{
      {{-1, 9999}, {-1, 9999}, {-1, 9999}}};
  for (const auto &[val, cnt] : map) {
    std::size_t insert = std::string::npos;
    for (size_t i = 0; i < most_common.size(); i++) {
      if (cnt < most_common[i][1]) {
        insert = i;
        break;
      }
    }
    if (insert == 0) {
      most_common[2] = most_common[1];
      most_common[1] = most_common[0];
    } else if (insert == 1) {
      most_common[2] = most_common[1];
    }
    if (insert != std::string::npos) {
      most_common[insert] = {val, cnt};
    }
  }

  return std::accumulate(most_common.begin(), most_common.end(), 1,
                         [](const auto &a, const auto &b) { return a * b[0]; });
}

static_assert(getAnswer() == -1);

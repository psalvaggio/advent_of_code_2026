#include <ranges>
#include <string_view>
#include <vector>

constexpr int getAnswer() {
  constexpr char data[] = {
#embed "input.txt"
  };
  std::string_view input_data{data, sizeof(data)};

  std::vector<std::vector<bool>> forest;
  for (auto line_subrange : std::views::split(input_data, '\n')) {
    auto line = std::string_view{std::ranges::begin(line_subrange),
                                 std::ranges::end(line_subrange)};
    if (line.size() == 0u)
      continue;

    auto &parsed_line = forest.emplace_back(line.size(), false);
    for (size_t i = 0; i < line.size(); i++) {
      parsed_line[i] = line[i] == '#';
    }
  }

  int res = 0;
  for (size_t r = 0; r < forest.size() - 1; r++) {
    for (size_t c = 0; c < forest[r].size() - 1; c++) {
      if (!forest[r][c])
        continue;

      for (size_t c1 = c + 1; c1 < forest[r].size(); c1++) {
        if (!forest[r][c1])
          continue;
        int d = c1 - c;
        int r1 = r + d;
        if (r1 >= forest.size())
          continue;
        if (forest[r1][c] && forest[r1][c1])
          res++;
      }
    }
  }

  return res;
}

static_assert(getAnswer() == 0);

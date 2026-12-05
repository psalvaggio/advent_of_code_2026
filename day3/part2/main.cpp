#include <ranges>
#include <string_view>
#include <vector>

constexpr int getAnswer() {
  constexpr char data[] = {
  // #embed "sample8.txt"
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

  const size_t nr = forest.size();

  int res = 0;
  for (size_t r = 0; r < nr - 1; r++) {
    for (size_t c = 0; c < forest[r].size() - 1; c++) {
      if (!forest[r][c])
        continue;

      for (size_t r1 = r; r1 < nr - 1; r1++) {
        for (size_t c1 = c + 1; c1 < forest[r].size(); c1++) {
          if (!forest[r1][c1])
            continue;
          int dx = c1 - c;
          int dy = r1 - r;

          int r2 = r1 + dx;
          int c2 = c1 - dy;
          if (r2 < 0 || c2 < 0 || r2 >= nr || c2 >= forest[r2].size())
            continue;
          if (!forest[r2][c2])
            continue;

          int r3 = r + dx;
          int c3 = c - dy;
          if (r3 < 0 || c3 < 0 || r3 >= nr || c3 >= forest[r3].size())
            continue;
          if (forest[r3][c3])
            res++;
        }
      }
    }
  }

  return res;
}

static_assert(getAnswer() == 0);

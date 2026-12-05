#include <algorithm>
#include <array>
#include <string_view>

constexpr int getAnswer() {
  constexpr char data[] = {
#embed "input.txt"
  };

  std::string_view input_data{data, sizeof(data)};

  std::array<int, 6> counts{{0, 0, 0, 0, 0}};
  for (char v : input_data) {
    int dst = 0;
    if (v == 'r')
      dst = 0;
    else if (v == 'o')
      dst = 1;
    else if (v == 'y')
      dst = 2;
    else if (v == 'g')
      dst = 3;
    else if (v == 'b')
      dst = 4;
    else if (v == 'v')
      dst = 5;
    else
      continue;

    counts[dst]++;
  }

  int dist = counts[0] * 6;
  counts[0] = 0;
  int cur_pos = 0;
  while (
      std::any_of(counts.begin(), counts.end(), [](int c) { return c > 0; })) {
    if (counts[cur_pos] > 0) {
      dist += counts[cur_pos] * 6;
      counts[cur_pos] = 0;
    } else {
      for (int i = 1; i < 6; i++) {
        int dst = cur_pos - i;
        if (dst < 0)
          dst += 6;

        if (counts[dst] != 0) {
          int diff = dst - cur_pos;
          if (diff <= 0)
            diff += 6;
          dist += diff;
          counts[dst]--;
          cur_pos = dst;
          break;
        }
      }
    }
  }
  return dist;
}

static_assert(getAnswer() == 0);

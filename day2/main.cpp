#include <string_view>

constexpr int getAnswer() {
  constexpr char data[] = {
#embed "input.txt"
  };

  std::string_view input_data{data, sizeof(data)};

  int dist = 0;
  int cur_pos = 0;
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

    int diff = dst - cur_pos;
    if (diff <= 0)
      diff += 6;
    dist += diff;
    cur_pos = dst;
  }

  return dist;
}

static_assert(getAnswer() == 0);
